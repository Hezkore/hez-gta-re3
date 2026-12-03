#!/bin/sh
# make_hlsl.sh [FILE.hlsl...]: make_hlsl.cmd for Linux, with mingw and Wine's D3DCompile.
# Builds the given shaders, or all of them, into obj/*.cso, then run makeinc_hlsl.sh.
cd "$(dirname "$0")" || exit 1
tool=$(mktemp -d) || exit 1
trap 'rm -rf "$tool"' EXIT
x86_64-w64-mingw32-gcc -O2 -o "$tool/hlslc.exe" hlslc.c -ld3dcompiler_47 || exit 1
[ $# -gt 0 ] || set -- *PS.hlsl *VS.hlsl
for f in "$@"; do
	case $f in
	*PS.hlsl) profile=ps_2_0 ;;
	*VS.hlsl) profile=vs_2_0 ;;
	*) echo "$f: not a PS or VS shader"; exit 1 ;;
	esac
	echo "$f"
	WINEDEBUG=-all wine "$tool/hlslc.exe" $profile "$f" "obj/${f%.hlsl}.cso" || exit 1
done
