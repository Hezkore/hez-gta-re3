#!/usr/bin/env bash
# Posts on issues by their labels from issue-bot.json, closes the questions nobody answers,
# and trims "[Bug]" style prefixes from the titles, since the labels say the same
set -euo pipefail

POSTS_FILE="$(dirname "$0")/issue-bot.json"
BOT="github-actions[bot]"
DAYS_TO_ANSWER=3
SECONDS_PER_DAY=86400
MOST_ISSUES=1000
TITLE_PREFIX='^\s*(\[[^\]]*\]\s*)+'

latest_nightly=$(gh api "repos/{owner}/{repo}/releases" \
	--jq '[.[] | select(.tag_name | startswith("nightly-"))] | first // error("no nightly release found")
		| "[\(.name)](\(.html_url))"')

CLOSE_POST=$(jq -r --arg days "$DAYS_TO_ANSWER" '.close | split("{days}") | join($days)' "$POSTS_FILE")

# What to do with an issue, from its labels and comments in the order they happened.
# A question is asked again after each labeling, a note only once.
# The opening of a post never changes, so the bot knows its own post for each label.
NEXT_STEP='
	(if $kind == "question"
	 then map(select(.event == "labeled" and .label.name == $label)) | last | .created_at
	 else "" end) as $since
	| map(select(.event == "commented" and .created_at > $since)) as $comments
	| ($comments | map(select(.user.login == $bot and (.body | startswith($opening)))) | last) as $post
	| if $post == null then "post"
	  elif $kind == "question"
		and ($comments | map(select(.user.login != $bot or .id == $post.id)) | last | .id) == $post.id
		and now - ($post.created_at | fromdateiso8601) >= $time_to_answer then "close"
	  else "wait"
	  end
'

next_step() {
	local number=$1 label=$2 kind=$3 opening=$4
	gh api "repos/{owner}/{repo}/issues/$number/timeline" --paginate \
		--jq '.[] | select(.event == "labeled" or .event == "commented")' |
		jq -rs --arg label "$label" --arg kind "$kind" --arg bot "$BOT" --arg opening "$opening" \
			--argjson time_to_answer "$((DAYS_TO_ANSWER * SECONDS_PER_DAY))" "$NEXT_STEP"
}

# Only the bot's own labels have a color in the file, the game labels come from label-game.yml
handle_post() {
	local entry=$1 label kind opening post not_with
	label=$(jq -r .label <<< "$entry")
	kind=$(jq -r .kind <<< "$entry")
	opening=$(jq -r .opening <<< "$entry")
	post="$opening$(jq -r --arg nightly "$latest_nightly" '.rest | split("{nightly}") | join($nightly)' <<< "$entry")"
	not_with=$(jq -c '.not_with // []' <<< "$entry")

	if jq -e 'has("color")' <<< "$entry" > /dev/null; then
		gh label create "$label" --color "$(jq -r .color <<< "$entry")" \
			--description "$(jq -r .description <<< "$entry")" --force > /dev/null
	fi

	gh issue list --label "$label" --state open --limit "$MOST_ISSUES" --json number,labels |
	jq -r --argjson not_with "$not_with" '.[] | select(any(.labels[].name; IN($not_with[])) | not) | .number' |
	while read -r number; do
		handle_issue "$number" "$label" "$kind" "$opening" "$post" || warn "#$number $label: failed"
	done
}

handle_issue() {
	local number=$1 label=$2 kind=$3 opening=$4 post=$5
	local step
	step=$(next_step "$number" "$label" "$kind" "$opening") || return
	echo "issue-bot: #$number $label: $step"

	case $step in
	post)
		gh issue comment "$number" --body "$post"
		;;
	close)
		gh issue close "$number" --comment "$CLOSE_POST"
		;;
	esac
}

# One failed issue is shown in the run but does not stop the others
warn() {
	echo "::warning::issue-bot: $1"
}

trim_titles() {
	gh issue list --state open --limit "$MOST_ISSUES" --json number,title |
	jq -c --arg prefix "$TITLE_PREFIX" \
		'.[] | select(.title | test($prefix)) | {number, title: (.title | sub($prefix; ""))} | select(.title != "")' |
	while read -r issue; do
		number=$(jq -r .number <<< "$issue")
		title=$(jq -r .title <<< "$issue")
		echo "issue-bot: #$number title: $title"
		gh issue edit "$number" --title "$title" || warn "#$number title: failed"
	done
}

jq -c '.posts[]' "$POSTS_FILE" | while read -r entry; do
	handle_post "$entry"
done
trim_titles
