A guestbook styled with daisyUI: `#include <daisyui.h>` (which includes Tailwind), daisyUI and Tailwind classes in the templates, `{{public:tailwind.css}}` linked in the layout, and the themes in `overrides/daisyui/daisyui.css`. The dark toggle in the navbar is daisyUI's theme controller, so it needs no JavaScript.

Its tests are in `tests/`: `guestbook.hurl` against the seeded guestbook, and the `empty_book` scenario, whose empty `welcome_seed.sql` leaves the seed out. Run them with `tests/run.sh` (needs [Hurl](https://hurl.dev)).
