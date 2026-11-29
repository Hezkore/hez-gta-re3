#!/usr/bin/env bash
# Posts once on every issue that gets a label with a post, closes the ones nobody answers,
# and trims "[Bug]" style prefixes from the titles, since the labels say the same
set -euo pipefail

BOT="github-actions[bot]"
DAYS_TO_ANSWER=3
SECONDS_PER_DAY=86400
MOST_ISSUES=1000
TITLE_PREFIX='^\s*(\[[^\]]*\]\s*)+'

latest_nightly=$(gh api "repos/{owner}/{repo}/releases" \
	--jq '[.[] | select(.tag_name | startswith("nightly-"))] | first // error("no nightly release found")
		| "[\(.name)](\(.html_url))"')

# Each label with a post: name, color, description, and the post in two parts.
# The first part never changes, so the bot knows its own post for each label.
LABELS=(
	"potentially fixed"
	"3002a1"
	"Potentially fixed in the latest or upcoming nightly, please confirm it works"
	"This issue is potentially fixed in the latest nightly release"
	", $latest_nightly.
Please confirm."

	"needs info"
	"fbca04"
	"Lacks the information needed to look into it"
	"This issue lacks vital information"
	", such as the steps to repeat it.
Please add more details."
)
FIELDS_PER_LABEL=5

CLOSE_POST="No one responded in $DAYS_TO_ANSWER days, so I am closing this issue.
Reply if it still needs a look."

# What to do with an issue, from its labels and comments in the order they happened
NEXT_STEP='
	(map(select(.event == "labeled" and .label.name == $label)) | last | .created_at) as $labeled_at
	| map(select(.event == "commented" and .created_at > $labeled_at)) as $comments
	| ($comments | map(select(.user.login == $bot and (.body | startswith($opening)))) | last) as $post
	| if $post == null then "post"
	  elif ($comments | last | .id) == $post.id
		and now - ($post.created_at | fromdateiso8601) >= $time_to_answer then "close"
	  else "wait"
	  end
'

next_step() {
	local number=$1 label=$2 opening=$3
	gh api "repos/{owner}/{repo}/issues/$number/timeline" --paginate \
		--jq '.[] | select(.event == "labeled" or .event == "commented")' |
		jq -rs --arg label "$label" --arg bot "$BOT" --arg opening "$opening" \
			--argjson time_to_answer "$((DAYS_TO_ANSWER * SECONDS_PER_DAY))" "$NEXT_STEP"
}

handle_label() {
	local label=$1 color=$2 description=$3 opening=$4 rest=$5
	gh label create "$label" --color "$color" --description "$description" --force > /dev/null

	gh issue list --label "$label" --state open --limit "$MOST_ISSUES" --json number --jq '.[].number' |
	while read -r number; do
		handle_issue "$number" "$label" "$opening$rest" "$opening" || warn "#$number $label: failed"
	done
}

handle_issue() {
	local number=$1 label=$2 post=$3 opening=$4
	local step
	step=$(next_step "$number" "$label" "$opening")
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

for ((i = 0; i < ${#LABELS[@]}; i += FIELDS_PER_LABEL)); do
	handle_label "${LABELS[@]:i:FIELDS_PER_LABEL}"
done
trim_titles
