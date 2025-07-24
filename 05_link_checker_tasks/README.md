A link checker built on background work (`#include <task.h>`): adding a link queues the `check_link` task, which fetches the page with `http_fetch()` while the request returns at once; every way the fetch can fail runs the `mark_broken` routine; and the `recheck_links` cron schedule queues one check per link every hour (`queue_task()` with `.map_key`).

Its test scenario, `all_ok`, adds the app's own home page as the link, so the task's fetch reaches the app under test and the tests never reach the network. Run them with `tests/run.sh` (needs [Hurl](https://hurl.dev)).
