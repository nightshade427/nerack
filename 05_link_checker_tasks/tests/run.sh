#!/bin/sh
# Runs the link checker's tests with Hurl (https://hurl.dev) in the all_ok
# scenario, whose link is the app itself, then the coverage report.
set -eu
cd "$(dirname "$0")/.."
nerack test all_ok & pid=$!
trap 'kill $pid 2>/dev/null' EXIT
hurl --test --retry 20 --retry-interval 250 tests/all_ok/links.hurl
kill $pid; wait $pid || true
trap - EXIT
nerack test --report
