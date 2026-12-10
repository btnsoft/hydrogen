#!/usr/bin/env bash
# Builds the engine with every example and plays scripted scenarios with the autopilot, one screenshot each.
# usage: tools/ci/scenarios.sh <build folder> <output folder> [extra cmake arguments...]
# Fails when a scenario doesn't save its screenshot. Runs on macOS, Linux and Windows (Git Bash).
set -u
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
B=$1; O=$2; shift 2
mkdir -p "$B" "$O"; B=$(cd "$B" && pwd); O=$(cd "$O" && pwd)
# one build: the engine and SDL are compiled once for all the examples
echo "::group::build"
cmake -S "$ROOT" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release -DHYDROGEN_BUILD_EXAMPLES=ON -Wno-dev "$@" || exit 1
cmake --build "$B" || exit 1
echo "::endgroup::"

L=$O/list.txt; : > "$L"
add() { echo "$1|$2|$3" >> "$L"; }
add hello HelloWorld "60 shot $O/hello.tga; 61 quit"
add hello_click HelloWorld "20 click 480 320; 70 shot $O/hello_click.tga; 71 quit"
add match3 Match3 "90 shot $O/match3.tga; 91 quit"
add box2d DemoBox2D "10 click 870 25; 20 click 480 200; 40 click 300 250; 120 shot $O/box2d.tga; 121 quit"
for p in 1 2 3 4 5; do add game$p Game/part$p "100 shot $O/game$p.tga; 101 quit"; done
add demo Demo "30 shot $O/demo.tga; 31 quit"
t() { add demo_$1 Demo "20 click $2 $3; 90 shot $O/demo_$1.tga; 91 quit"; }
t tweens 90 104; t text 90 150; t progress 90 196; t drag 90 242; t drag2 90 288; t alphahit 90 334
t perf 90 380; t manageres 90 426; t texformat 90 472; t r2t 90 518; t texel 90 564; t edges 90 610
t touches 326 29; t sliding 326 75; t box9 326 121; t cliprect 326 167; t uber 326 213
t outerfont 326 259; t sdf 326 305; t mask 326 351; t polygon 326 397; t pptweens 326 535
t counter 526 29; t tweentext 526 75; t shine 526 121; t camera 526 167; t tiled 526 213; t ttfont 526 259
add demo_inputtext Demo "20 click 326 443; 40 click 480 130; 50 text hydrogen; 90 shot $O/demo_inputtext.tga; 91 quit"
add demo_mt Demo "20 click 90 426; 40 click 860 26; 50 click 860 68; 150 shot $O/demo_mt.tga; 151 quit"
add demo_sound Demo "20 click 526 305; 40 click 860 110; 60 click 860 26; 70 click 860 68; 250 shot $O/demo_sound.tga; 251 quit"
add demo_atlasjson Demo "20 click 526 351; 90 shot $O/demo_atlasjson.tga; 91 quit"

# a hung run is stopped after two minutes where `timeout` exists (not on a stock macOS)
T=; command -v timeout > /dev/null && T="timeout 120"
failed=0
while IFS='|' read -r name ex script; do
	b=$B/examples/$ex
	# the one program in the example's build folder (the hydrogen tool, if built, lives below it)
	exe=$(ls "$b"/*.exe 2>/dev/null | head -1)
	[ -n "$exe" ] || exe=$(find "$b" -maxdepth 1 -type f -perm -u+x ! -name "*.so*" ! -name "*.dylib" | head -1)
	(cd "$ROOT/examples/$ex/data" && HYDROGEN_AUTOPILOT="$script" $T "$exe" > "$O/$name.log" 2>&1)
	if grep -q "autopilot: saved" "$O/$name.log"; then
		echo "ok   $name"
	else
		echo "FAIL $name"; tail -20 "$O/$name.log"; failed=$((failed + 1))
	fi
done < "$L"
echo "$failed failed"
[ $failed -eq 0 ]
