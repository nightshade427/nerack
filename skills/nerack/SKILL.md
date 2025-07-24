---
name: nerack
description: Writing Nerack apps in C. app.c and modules/ folders, http() and nomadnet() resources, pipelines of steps, context and {{key}} interpolation, SQL and Mustache assets, events, routines, tasks, cron, and authentication. Use when creating or changing code or assets (.c, .h, .sql, .html, .md, .mu, .txt) in a Nerack project.
---

# Nerack: writing apps

Nerack is a declarative C framework for network apps. An app is a set of modules; each declares resources, databases, routines, tasks, and events whose pipelines (ordered lists of steps) turn a request into a response. Read Style, Syntax, and Gotchas before writing code, and use Signatures for exact field names.

## Mental model

- `app.c` at the project root is the app module (`app`). Every other module is a flat folder `modules/<name>/` (no subfolders but `tests/` and `public/`) with a `module.c`; the folder names it. `module(){...}` takes no name (its parentheses hold only module-wide `error()`/`repair()` handlers) and runs once at boot to register declarations. A module body holds `http()`/`nomadnet()` resources, `<engine>()` databases, `routine()`, `task()`/`cron()`, `publish()`/`subscribe()`, and `*_template()` assets. There is no module-level middleware: shared steps go in a resource's `pre()`.
- Each module is a unit that sees only its own files and assets, the root's assets and root libraries, and the bundled and vendor modules it includes; modules reach each other only by name (`{{url:<module>:<resource>}}`, events). A root `app.h`, if present, is included in every file of the app, so app-wide choices (the UI modules a shared layout uses) live there once.
- A request runs the resource's `pre()`, then the pipeline for its verb. Each step finishes before the next starts, or raises an error. A pipeline with no response step returns an empty success (HTTP 200).
- Context is a key/value store for one pipeline run (a request, task, cron run, or event delivery). Scopes: bare keys (values the app's steps write), `input:x` (raw parameters), `client:x` (request headers, lowercase, `-` as `_`), `cookie:x` (the app's own cookies, verified), `server:client_ip|method|path|url`, `env:x` (environment variables, lowercased), `secret:x` (secrets, never in `env:`; templates and interpolated fields read one only with `{{secret:x}}`), `error:x`. `validate()` checks a key and copies it to its unprefixed name (`input:title` → `title`). Never authorize on `input:` or `client:` values.
- A value is a string, a table of records (query and fetch results), a blob (`{data, size}`: uploads, `BLOB` columns), or an opaque C pointer. `{{key}}` interpolates strings and tables into SQL, templates, URLs, and headers; SQL also binds blobs; opaque values are invisible to both.
- Templates and SQL are assets, never context. A step's template key names an asset of its own type: `html("todos", ...)` renders `todos.html`, `sql_query({"todos_db", "get_todos", ...})` runs `get_todos.sql`.
- The core knows no protocol. `http.h` and `nomadnet.h` (Reticulum) are modules; one app can serve both, sharing databases, routines, and events.
- The DSL is C: declarations and pipelines are C code checked by the C compiler, and where no step fits, a `run()` step is plain C in the same file.
- C23 with clang blocks (`^(){...}`), `nullptr`, `bool`, `constexpr`, designated initializers. App code never calls `malloc`/`free` or manages threads or locks.

## Style

- Hypermedia first: render HTML (http) or Micron (nomadnet) on the server. Forms use POST-redirect-GET; live updates are `datastar()` patches over a resource's `sse()` channel. JSON endpoints only for API clients or a single-page app's backend.
- One module per domain slice (`todos`, `activity`), owning its databases, SQL, templates, resources, and events. Modules talk only through events and links to each other's pages, never each other's databases or assets.
- Logic lives in steps: SQL in `.sql` assets, markup in templates, only shaping and decisions in `run()`. Prefer a declarative step over C, and many small steps over one large one (see Gotchas).
- Key suffixes: `_s` rendered string, `_data` table, `_d` single-row table; validated inputs and flags bare (`title`, `is_urgent`). Database keys end in `_db`; SQL assets are verbs (`get_todos`), templates nouns (`todo_row`).

```
.
├── app.c              # the app module; shared resources such as home
├── app.h              # optional: included in every file of the app (app-wide #includes, e.g. tailwind.h)
├── layout.html        # app assets sit at the root; every module sees them
├── pricing.c          # root library: plain C every module may call ("pricing.h")
├── pricing.h
├── modules/
│   └── todos/         # the todos module (no subfolders but tests/ and public/)
│       ├── module.c
│       ├── format.c   # plain C only todos uses ("format.h")
│       ├── format.h
│       ├── todos.html # module assets are private to todos
│       ├── todos.mu   # same key, Micron, for nomadnet()
│       ├── get_todos.sql
│       └── tests/search_todos/  # todos' part of a test scenario: assets replacing its own (<context_key>.key.json/.key.csv/.key.txt mocks, <seed_key>.sql seeds, any file)
├── overrides/         # changes to bundled and vendor modules
│   └── cookie_auth/   # module.c (empty module(){} for assets only), login.html
├── tests/             # the app's tests and its part of each scenario (nerack test <scenario>)
├── public/            # static files: {{public:file}}
├── vendor/            # prebuilt libraries: name.h, name.<arch>.so (dev), name.<arch>.a (production)
├── data/              # the SQLite databases (relative paths: file:todo.db is data/todo.db); gitignored
├── Dockerfile         # the Docker image (nerack docker writes a starter once; edit freely)
└── compose.yml        # how the image runs (likewise)
```
Module folder names are C identifiers, unique against `app`, bundled modules, and vendor libraries, and never `overrides` or `nerack` (the core's name). Nerack never enters any other root folder, so docs, scripts, and `node_modules/` can sit beside the app. Never edit `.build/`, `.nerack/local/`, `.nerack/version`, or `output/` (`nerack pin` changes the version); `.nerack/arch`, the architectures the app ships for, is the project's to change. Running, testing, checking, and building the app (`nerack`, `nerack test`, `nerack info`, `nerack build`) are in the `nerack-cli` skill; shipping it is in `nerack-deploy`.

## Syntax

- Every step is a macro over a struct literal. Leading values are positional in field order (see Signatures), the rest are named: `sql_query({"todos_db","get_todos","todos_data"})` = `sql_query({.database_key="todos_db", .template_key="get_todos", .context_key="todos_data"})`.
- List steps take one `{...}` per item, and items run concurrently: `validate`, `sql_query`, `fetch`, `http_headers`, `http_cookies`. Write `validate({"input:title", not_empty_valid})`, never `validate("input:title", ...)`.
- Other steps take fields directly: `html("todos", "todos_s")`.
- A declaration takes its name and fixed values, then its parts in any order: steps, verb pipelines (`pre(steps...)`, `get(steps...)`, ...), handlers (`error(code, steps...)`, `repair(code, steps...)`), key lists (`accepts("key", ...)`). A part written twice appends; a part the declaration does not take fails to compile. Declarations are statements ending in `;`.
- Module-wide handlers go in `module()`'s parentheses: `module(error(http_not_found, html("404", "nf_s"), http_response("nf_s"))){ ... }`.
- A list inside a step's settings is `strings("a", ...)` (`.types`, `.data`) or `pairs({"Name", "value"}, ...)` (`.headers`).
- Every step also takes `.if_context_key`, `.unless_context_key`, `.map_key`, `.map_row_key` (per item in list steps).

## Signatures

Fields in positional order; `{...}` is a nested list, `, ...` a list step.
```c
// nerack.h
module(error(...), repair(...)){ ... }        // module-wide handlers, optional
asset_type("ext");                // in module(): a file type this module's steps read; the scan takes it where the module is included
build_hook(hook);                 // in module(): bool hook(build_context const * b), run at build time per including module
routine(routine_key, steps...);   // inline: shares the caller's context and handlers
pre(steps...)  get(steps...)  post(steps...)  put(steps...)  patch(steps...)  delete(steps...)
error(code, steps...)  repair(code, steps...)  accepts("key", ...)
text_template(.template_key, .template);           // declares <key>.txt
validate({.context_key, .regex, .error_message, .optional, .default_value, .types = strings("image/png", ...), .max_bytes}, ...)
join(.parent_context_key, .parent_field_key, .child_context_key, .child_field_key, .parent_child_join_key)
run(^(){ ... })          // .call: a block; a named function is called from one: run(^(){ fn(); })
run_worker(^(){ ... })   // + .queue = "name": one call at a time
run_routine(.routine_key)                          // takes the step options: one condition for a group of steps
text(.template_key, .context_key)                  // renders <key>.txt, no escaping
fetch({.method, .url, .context_key, .body_key, .mime, .headers = pairs({"Name", "value"}, ...)}, ...)  // .mime defaults to mime_text

// sqlite.h includes sql.h (other SQL engines: postgres.h, mysql.h, ..., same shape)
sqlite(database_key, connection, migrations("key", ...), seeds("key", ...));
sql_query({.database_key, .template_key, .context_key, .error_on_empty}, ...)  // any SQL engine
sql_template(.template_key, .template, .engine);   // declares <key>.sql (.engine: <key>.<engine>.sql)

// http.h
http(resource_key, url, pre/get/post/put/patch/delete(...), sse(channel, steps...), error/repair(...));
html_template(.template_key, .template);           // declares <key>.html
markdown_template(.template_key, .template);       // declares <key>.md
json_template(.template_key, .template);           // declares <key>.json
html(.template_key, .context_key)                  // renders <key>.html or <key>.md (GitHub-flavored Markdown to HTML)
json(.template_key, .context_key)                  // renders <key>.json (JSONC in, strict JSON out)
http_response(.context_key, .status, .mime)  // .mime defaults to mime_html
http_file_response(.table_key)                     // one-row table: data, type, name
http_sse(.channel, .event, .comment, .data = strings("line", ...))
http_headers({.key, .value}, ...)
http_cookies({.key, .value}, {.key[, .value]}, ...) // first pair is the cookie, the rest its attributes
http_redirect(.module_key, .resource_key)          // any module's resource, always naming the module
http_redirect_external(.url)                       // off-site 302
http_url(.module_key, .resource_key, .context_key)  // full URL (APP_URL + path) into a key
http_reroute(.resource_key)

// nomadnet.h
nomadnet(resource_key, url, pre/get/post/put/patch/delete(...), error/repair(...));
micron_template(.template_key, .template);         // declares <key>.mu
micron(.template_key, .context_key)
nomadnet_response(.context_key)
nomadnet_reroute(.resource_key)

// pubsub.h
publish(event_key, gives("key", ...));
subscribe(event_key, accepts("key", ...), steps..., error/repair(...));
emit(.event_key)

// task.h
task(task_key, accepts("key", ...), steps..., error/repair(...));
queue_task(.task_key)
cron(cron_key, schedule, steps..., error/repair(...));

// datastar.h: name every field after .channel (the second positional field is .elements_key)
datastar(.channel, .elements_key, .javascript, .target, .signals_key, .mode)

// cookie_auth.h (includes auth.h)
cookie_logged_in()  cookie_session()  cookie_login()  cookie_logout()  cookie_signup()  cookie_link()  cookie_sign_in()  auth_user()

// nomadnet_auth.h (includes auth.h)
nomadnet_logged_in()  nomadnet_session()  nomadnet_login()  nomadnet_signup()  nomadnet_link()  nomadnet_sign_in()  auth_user()

// htmx.h, tailwind.h, daisyui.h: no steps, only static files ({{public:htmx.min.js}}, {{public:tailwind.css}}, which daisyui.h's components share; datastar.h adds {{public:datastar.js}})
```

## Gotchas

- List steps need inner braces: `validate({...})`, `sql_query({...})`, `fetch({...})`.
- No dot notation in templates: `{{#a}}{{b}}{{/a}}`, never `{{a.b}}`.
- Regex is POSIX extended: `[0-9]`, `[[:space:]]`, never `\d` or `\s`.
- Only two kinds of name cross modules, resources and events; databases, routines, tasks, assets, and handlers resolve within the module, and reroutes stay in it. Context keys belong to the run, not a module: every step of a run reads and writes the same keys. Every name is checked at boot: an unknown name, `sql_query` on a non-SQL database, a `{{url:}}` without its module, or another module's database, routine, or asset fails it. So does a context key a template, SQL asset, or interpolated field reads that no earlier step can set (partials and routines: at least one place using them), a `server:` name its protocol does not set, and a name inside a query's table section that is neither a column (the SQL is prepared against the database's info copy, `<name>_info`: its migrations, no data) nor a settable key. What only the running app knows (sections over `fetch()`/`run()` tables or SQL with sections, `.map_key` fields, keys after a `run()`) is checked in dev as it renders: the console lists names a request rendered with no value anywhere yet, and `nerack test --report` fails after a test suite while any never had one in any run (a scenario's mocks can supply them; see `nerack-cli`). Each key has one writer per run: a step whose key is already set when reached is skipped. When an earlier writer always sets it (a key file, a step without `.if_context_key`/`.unless_context_key`), dev warns that the step never runs and `nerack build` fails; when the earlier writers are conditional, dev checks at run time and `nerack test` fails on a collision; production lets the first writer win. `input:`/`client:`/`cookie:` are never checked; every `env:`/`secret:` name read must be set at startup.
- An override (`overrides/<name>/module.c`) of a bundled or vendor module replaces its same-named resources, assets, routines, tasks, cron schedules, handlers, published events (their `gives()`, checked against subscribers as usual), and databases (any engine of the same kind: SQL for SQL) and adds new ones. Bundled database keys: `auth_db`, `cookie_auth_db`, `nomadnet_auth_db`, `pubsub_db` (events), `task_db` (tasks), all SQLite in `data/` by default. App modules cannot be overridden.
- Context keys are global to the run: give each output its own key (a second writer of a key is skipped, above).
- A template key names an asset, never a context value; never build a template or SQL from context.
- Includes: `html`/`json`/`http_*` need `http.h`; `micron`/`nomadnet_response`/`nomadnet_reroute` `nomadnet.h`; `cookie_*` `cookie_auth.h`; other `nomadnet_*` `nomadnet_auth.h`; `publish`/`subscribe`/`emit` `pubsub.h`; `task`/`queue_task`/`cron` `task.h`; `datastar` `datastar.h`.
- A reroute runs the target's GET, not the current verb. Each resource's `pre()` runs at most once per request.
- State-changing actions (logout, delete) are POST forms or Datastar actions, never links.
- A query result is a table: `{{#todo_data}}...{{/todo_data}}` even for one row.
- Templates hold no logic (no comparisons or arithmetic): compute a flag named for the question (`is_owner`, `is_overdue`) in SQL when it comes from the row (`owner_id = {{user_id}} as is_owner`; `0`/`1` are false/true), in `run()` when it needs several results or C, and test it with `{{#is_owner}}`. Empty states need no flag: `{{^todos}}` is true for a zero-row table. When the response itself changes (another template, a redirect), gate the step with `.if_context_key` instead.
- `run()` must not block; use `run_worker()`.
- `error_set()` does not stop the block: the step finishes, then the handler runs. Return right after it when nothing else should run.
- Break every job into small steps: several short `run()`/`run_worker()` steps, one action each, never one large block. Each step is its own span and log line, an error fires as soon as its step finishes, a repair reruns only that step, and a task resumes from it. To see what code does, split the step; do not add `printf`/`fprintf(stderr, ...)`. There is no logging call; `stdout`/`stderr` reach the logs, but use them only as a last resort, when one step must report something its span cannot show.
- Keep no mutable globals: pipelines run on many threads at once, and dev reloads reset a saved file's globals. Globals hold constants; changing state goes in a database, per-run state in context. Call only thread-safe library functions; put a library that is not on one `run_worker(.queue = ...)`. No `thread_local`, threads, `atexit`, or signal handlers in app code: dev and the build reject them (old code is unloaded on reload).
- Events and tasks run at least once (a crash replays the event, or reruns the step that was running), so make subscribers and task steps with outside effects idempotent. Subscribers run after the emitting run, never inside it.
- Every file compiles with `-Wall -Wextra`; a format string that is not a literal is an error even in dev, and `nerack build` fails on any warning.
- No built-in test runner: apps are tested from outside, over their protocols, with whatever tools the project uses. Never write C harnesses against Nerack internals.

## Framework-handled (do not reimplement)

Per-run memory, SQL injection (bound parameters), XSS (escaping), CSRF (same-origin checks, `SameSite=Lax`; no tokens), concurrency and connection pooling, durable events and tasks, OpenTelemetry per step, compilation and hot reload.

## Reference

Read the file for what the task touches:

- [references/steps.md](references/steps.md): what each step does: validation, uploads, SQL, joins, rendering, responses, redirects and reroutes, headers and cookies, SSE and Datastar, `.map_key`, `.if_context_key`.
- [references/resources.md](references/resources.md): resources, assets and their visibility, templates and their helpers (`{{url:}}`, `{{method:}}`), layouts, Micron, errors and repairs.
- [references/events-tasks.md](references/events-tasks.md): events, routines, tasks, and cron.
- [references/bundled-modules.md](references/bundled-modules.md): the bundled modules: htmx, Datastar, Tailwind, daisyUI, session auth for HTTP and NomadNet (one user across protocols, `auth_user()`, user events).
- [references/c-api.md](references/c-api.md): the C API inside `run()` and `run_worker()`, plain C and root libraries, vendor libraries, exports, and the constants (verbs, statuses, mime types, validators).
- [references/recipes.md](references/recipes.md): short patterns: custom validation, per-user databases, htmx fragments, JSON APIs, outbound calls, background and scheduled jobs, blocking C.
- [references/examples.md](references/examples.md): two complete modules: todos with an event subscriber, and a live chat over HTTP and NomadNet.
