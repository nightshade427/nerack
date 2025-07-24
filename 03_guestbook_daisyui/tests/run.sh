#!/bin/sh
# Runs the guestbook's tests with Hurl (https://hurl.dev): the default run,
# then each scenario, each against its own `nerack test`, then the coverage
# report over all of them.
set -eu
cd "$(dirname "$0")/.."
run(){ # run <hurl files> [scenario]
  files=$1; shift
  nerack test "$@" & pid=$!
  trap 'kill $pid 2>/dev/null' EXIT
  hurl --test --retry 20 --retry-interval 250 $files
  kill $pid; wait $pid || true
  trap - EXIT
}
run tests/guestbook.hurl
run tests/empty_book/empty.hurl empty_book
nerack test --report
