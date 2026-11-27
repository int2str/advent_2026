#!/usr/bin/env bash
#
# Creates a new puzzle day from template/day.cc.
#
#   ./new_day.sh 3 "Mull It Over"
#
# -> 03/day_03.cc, 03/sample.txt, 03/input.txt and an updated days.ninja
#
set -euo pipefail
cd "$(dirname "$0")"

usage() {
  echo "Usage: $0 <day 1-25> [\"Puzzle Title\"]" >&2
  exit 1
}

[[ $# -ge 1 && $1 =~ ^[0-9]+$ ]] || usage
day=$((10#$1))
((day >= 1 && day <= 25)) || usage

dd=$(printf '%02d' "$day")
title=${2:-}
# The title becomes the test namespace: Day03::Mull_It_Over::sample
tests=$(sed -E 's/[^A-Za-z0-9]+/_/g; s/^_+|_+$//g; s/^([0-9])/_\1/' <<<"$title")
tests=${tests:-Tests}
heading="Day ${day}${title:+: $title}"

if [[ -e $dd ]]; then
  echo "$dd/ already exists" >&2
  exit 1
fi

source=$(<template/day.cc)
source=${source//'{{DAY}}'/"$day"}
source=${source//'{{DD}}'/"$dd"}
source=${source//'{{HEADING}}'/"$heading"}
source=${source//'{{TESTS}}'/"$tests"}

mkdir "$dd"
printf '%s\n' "$source" >"$dd/day_$dd.cc"
: >"$dd/sample.txt"
: >"$dd/input.txt"

./configure.sh

cat <<EOF

Created $heading
  $dd/day_$dd.cc
  $dd/sample.txt   <- paste the example here
  $dd/input.txt    <- paste your puzzle input here

  ninja && ./build/advent2026 -v -1 Day$dd
EOF
