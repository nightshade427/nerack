[← Back to README](./README.md)

# Reference

* [Installing](#installing)
* [Setup](#setup)
  * [Versions](#versions)
  * [Architectures](#architectures)
* [Commands](#commands)
* [Configuration](#configuration)
* [Project Layout](#project-layout)
* [Modules and Composition](#modules-and-composition)
* [Context](#context)
* [Assets](#assets)
* [Templates](#templates)
* [Pipeline Steps](#pipeline-steps)
* [Conditionals](#conditionals)
* [Iteration](#iteration)
* [Imperative API](#imperative-api)
* [Error and Repair Pipelines](#error-and-repair-pipelines)
* [Databases](#databases)
* [Event Pipelines](#event-pipelines)
* [Routines](#routines)
* [Tasks](#tasks)
* [Protocols](#protocols)
  * [http](#http)
  * [nomadnet](#nomadnet)
* [Bundled Modules](#bundled-modules)
* [Static Files](#static-files)
* [Inspecting an App](#inspecting-an-app)
* [Testing](#testing)
  * [Scenarios](#scenarios)
  * [Coverage](#coverage)
* [Building and Deploying](#building-and-deploying)
  * [Deploying with Docker](#deploying-with-docker)
  * [Scaling](#scaling)
  * [Cleaning up](#cleaning-up)
* [External Dependencies](#external-dependencies)
  * [Your own C code](#your-own-c-code)
  * [Exporting](#exporting)

## Installing

Nerack runs on Linux, on x86_64 and on arm64; the steps are the same on both, and only the binary differs. On a Mac or a Windows machine it runs inside a Linux environment of the machine's own architecture, so nothing is emulated. Whichever machine you develop on, `nerack build` writes the binaries for the servers you deploy to (see [Architectures](#architectures)).

**Linux.** Download the `nerack` binary for your architecture (`uname -m` prints `x86_64` or `aarch64`), make it executable, and put it on your `PATH`. It needs nothing else: no compiler, libraries, or toolchain, only a glibc-based distribution (Ubuntu, Debian, Fedora, and the like; not Alpine), for the Tailwind CSS compiler it carries. The binaries `nerack build` writes run on any Linux. Docker is needed only for `nerack docker`.
```bash
chmod +x nerack && mv nerack ~/.local/bin/
nerack --version
```

**Mac (Apple silicon).** Create an arm64 Linux machine, then follow the Linux steps inside it. OrbStack and Lima make one in a command, and OrbStack brings Docker with it:
```bash
orb create ubuntu nerack     # OrbStack; then: orb -m nerack
limactl start --name=nerack  # or Lima; then: limactl shell nerack
```
Keep projects in the Linux machine's own home folder, not in a folder shared from macOS. `localhost:3000` in the Mac's browser reaches the dev server. Edit with an editor that works inside the Linux machine, such as VS Code with Remote-SSH or JetBrains Gateway.

**Windows (x86_64 or arm64).** Install WSL2, which gives you Ubuntu, then follow the Linux steps inside it:
```powershell
wsl --install
```
Keep projects in your WSL home folder (`~`), never under `/mnt/c`. `localhost:3000` in the Windows browser reaches the dev server. Edit with VS Code's WSL extension. For `nerack docker`, use Docker Desktop with its WSL integration, or install Docker inside WSL.

## Setup

`nerack setup` makes a project ready to run on this machine. Everything it writes is gitignored:

* `.nerack/local/`: this machine's setup, which `.nerack/.gitignore` keeps out of git.
* Nerack's skills for coding agents, in `.claude/skills/` (Claude Code) and `.agents/skills/` (the shared location other agents read): `nerack` for writing apps, `nerack-cli` for the command line, and `nerack-deploy` for shipping. Agents load them when a task calls for them. Every setup, and `nerack pin`, makes the `nerack` and `nerack-*` folders there match the version that runs, and leaves every other skill alone.

A project without `.nerack/version` is new, so setup pins it first. `nerack pin` writes the project's files, which you commit:

* `app.c`, a hello-world app, when the project has none.
* `.nerack/version`: the version of Nerack the project is written against.
* `.nerack/arch`, when the project has none: the architectures `nerack build` builds for, `x86_64` to start (see [Architectures](#architectures)). It is the project's choice, so pin never rewrites it.
* `.nerackignore`'s Nerack block, listing what the scan skips by default: documentation and agent files such as `README.md` and `CLAUDE.md`. Pin rewrites the block, between `# >>> nerack` and `# <<< nerack`, for its version, and never touches your lines below it (see [Assets](#assets)).
* `.nerack/.gitignore`, ignoring `local/`, and `.gitignore` entries for `.build/`, `output/`, `data/` (the databases), `.env` (local settings), `.clangd`, and Nerack's skill folders, each added when missing.

In a cloned project, which is already pinned, setup changes none of the committed files, so `git status` stays clean.

`nerack` runs setup by itself when the project is not set up on this machine, or was set up for another version of Nerack. It never writes into a folder that is not a project or an empty one, so running it in the wrong folder changes nothing. Other commands (`nerack build`, `nerack lsp`, `nerack info`) need no setup, so CI and Docker builds run it in a fresh clone.

### Versions

`.nerack/version` pins the project to one version of Nerack. In a project pinned to another version, `nerack` runs that version in its place when it is installed (below), and otherwise `nerack` and `nerack build` stop, naming the version to get. `nerack pin` moves the project to the version you run, rewriting `.nerack/version` and `.nerackignore`'s Nerack block and setting this machine up for it; commit the change, and each teammate's next `nerack` asks for that version. During the beta, versions are numbered `0.0.N`.

Several versions live side by side. Each copies itself into `~/.local/share/nerack/versions/` the first time it runs, and a command run in a project pinned to another installed version runs that version instead, so an upgrade never breaks a project. The `nerack` you run directly is the one new projects and `nerack pin` use. To install the version a project pins, run its binary once from anywhere. `nerack versions` lists the installed versions, marking the one running and the one the project pins.

### Architectures

Nerack builds for Linux on x86_64 and on arm64 (aarch64, such as AWS Graviton), from a machine of either kind. `.nerack/arch` lists what the project ships, one architecture per line, `x86_64` or `aarch64`:
```
x86_64
aarch64
```

`nerack build` writes `output/app.<arch>` for each, and `nerack docker` builds `<project folder>:latest-<arch>` for each. `--arch` builds others for one run without changing the file, comma-separated, and takes `amd64` and `arm64` as well, as Docker names them; a CI job per architecture uses it too:
```bash
nerack build --arch arm64
nerack docker --arch x86_64,arm64
```

Dev mode always runs on the machine you develop on. Exports cover both architectures whatever the project builds for (see [Exporting](#exporting)), and a vendor library needs the files for each architecture it is used on (see [External Dependencies](#external-dependencies)).

## Commands

Run every command in the project root.

| Command | What it does |
|---|---|
| `nerack` | Dev mode: compiles the app into `.build/`, serves it, and reloads on every save. Sets the project up first when it needs it (see [Setup](#setup)). |
| `nerack test [scenario]` | Dev mode for tests: as strict as `nerack build`, on fresh copies of the databases every run, with `.env.test` over `.env`, and with a test scenario's assets (mocks, seeds, any file) in place of the app's when named. `nerack test --report` checks what the runs covered (see [Testing](#testing)). |
| `nerack build` | The production binary for each architecture in `.nerack/arch`, `output/app.<arch>` (`--arch` picks others for one run; see [Building and Deploying](#building-and-deploying)), plus a package for each exported module (see [Exporting](#exporting)). Fails on any compiler warning. |
| `nerack docker` | `nerack build`, then one Docker image per architecture, `<project folder>:latest-<arch>`, built with Docker from the project's `Dockerfile`, which the first run writes as a starter (see [Deploying with Docker](#deploying-with-docker)). |
| `nerack info` | Lists the app's resources and events, with their modules, and the modules; `nerack info module <module>` and `nerack info resources\|events\|tasks\|routines\|dbs\|overrides [module]` show the detail (see [Inspecting an App](#inspecting-an-app)). |
| `nerack clean` | Removes `.build/`, `output/`, the editor's index, and the databases' info copies and leftover test copies; never the databases themselves. |
| `nerack lsp` | A language server (clangd) for the project, on stdin and stdout. |
| `nerack debug` | Dev mode under the debugger (LLDB), pipeline-aware: a breakpoint on a step's line stops when a run reaches it, stepping goes step to step, and the run's context can be inspected. |
| `nerack dap` | The same debugger for editors, over the Debug Adapter Protocol: Neovim, Zed, Helix, and Emacs run it as their adapter; VS Code through LLVM's LLDB DAP extension, with its adapter path set to `nerack dap`. |
| `nerack setup` | Sets the project up on this machine. |
| `nerack pin` | Pins the project to this version of Nerack. |
| `nerack versions` | Lists the installed versions of Nerack. |
| `nerack remove <version>...` | Removes installed versions and their caches. |
| `nerack prune` | Removes every cache not in use. |
| `nerack --version` | Prints the version, and the project's pin when it differs. |

## Configuration

Settings are environment variables, Nerack's, its modules', and the app's own alike; neither the production binary nor `nerack` takes setting flags. Every variable but secrets is also in context as `env:<lowercased name>`, holding the value in effect (`WORKER_COUNT` → `env:worker_count`, `IDP_URL` → `env:idp_url`).

Secrets live apart, in the `secret:` scope, never in `env:`. Each file in `/run/secrets/`, where Docker, Swarm, and Kubernetes mount secrets, becomes the secret named after it (`/run/secrets/cookie_secret` is `secret:cookie_secret`, with a trailing newline trimmed), and so does each environment variable named `SECRET__<NAME>` (`SECRET__API_KEY` is `secret:api_key`). When a secret is set in more than one place, the variable wins over the file, and both win over `.env`; startup logs which source won, naming both and never the value. Templates read a secret only through the [`{{secret:name}}`](#templates) helper. Every `env:` and `secret:` name the app reads must be set when the process starts, in dev and production, or it refuses to start, naming each missing one: the names its templates and interpolated fields read, and those a module reads in C, such as `http`'s `cookie_secret` (see [http_headers and http_cookies](#http_headers-and-http_cookies)). Secret values never appear in logs, telemetry, or task checkpoints, and never on the command line.

In dev, `nerack` also reads the project's `.env` file (`KEY=value` lines), for local settings and secrets alike (`SECRET__API_KEY=...` for a secret); a variable or secret already set wins. `nerack test` reads `.env.test` before it, so a test's values win over `.env`'s (see [Testing](#testing)). The production binary reads neither. `nerack pin` adds `.env` to `.gitignore`, so it is never committed by accident; `.env.test` holds nothing private and is committed.

Nerack's own settings are below; each bundled module lists its own in its section, such as [http](#http)'s `PORT` and [cookie_auth](#cookie_auth)'s session lifetimes.

| Variable | Default | Purpose |
|---|---|---|
| `WORKER_COUNT` | half the CPU cores, at least 2 | Threads for `run_worker()`, database calls, and other blocking work. |
| `SHUTDOWN_TIMEOUT` | `8` | Seconds a stopping process (SIGTERM or SIGINT) gives in-flight requests and task steps to finish; a task step cut off then reruns when its task resumes. Connections that stay open (streams, links) are closed at once, and clients reconnect. |
| `SSL_CERT_FILE` | system store, else built in | CA certificates `fetch()` trusts for `https://`: this file, else the host's (`/etc/ssl/certs/ca-certificates.crt`), else a bundle built into the binary. |
| `OTEL_EXPORTER_OTLP_ENDPOINT` and other `OTEL_*` | `http://localhost:4318` | Where OpenTelemetry data goes; the standard `OTEL_*` variables apply, and `OTEL_SERVICE_NAME` defaults to the project folder's name. |

## Project Layout

An app is a folder whose file names say what everything is. The root holds `app.c`, the app module, along with the app's assets and any plain C every module may use. Every other module gets a folder of its own in `modules/`, named after it, holding its `module.c`, its assets, and any C files of its own.

```
my_app/
├── app.c # module(){...}: the app module, named app
├── app.h # in every file of the app: app-wide includes, such as tailwind.h
├── home.html # → app
├── layout.html # → app, and every module
├── 404.html # → app, and every module
├── pricing.c # plain C any module can call
├── pricing.h # #include "pricing.h"
├── modules/ # the app's other modules
│   └── todos/ # the todos module
│       ├── module.c # module(){...}
│       ├── format.c # plain C only todos uses
│       ├── format.h # #include "format.h"
│       ├── todos.html # → todos
│       ├── create_todos_table.sql # → todos
│       ├── get_todos.sql # → todos
│       └── tests/ # todos' part of each test scenario
│           └── search_todos/ # nerack test search_todos
├── overrides/ # changes to bundled and vendor modules
│   └── cookie_auth/
│       ├── module.c # module(){ http("login", "/login", ...); }
│       └── login.html
├── tests/ # the app's tests, and its part of each test scenario
│   └── search_todos/
├── public/ # static files, served directly
│   └── favicon.png
├── vendor/ # prebuilt libraries
├── output/ # what nerack build produces
├── data/ # the app's databases, never committed
├── Dockerfile # the app's Docker image, written by the first nerack docker
├── compose.yml # how the image runs, written by the first nerack docker
└── .nerack/ # Nerack's files for the project (see Commands)
    ├── version # the version of Nerack the app uses, committed
    ├── arch # the architectures nerack build builds for, committed
    ├── .gitignore # keeps local/ out of git
    └── local/ # this machine's setup, not committed
```

The rules are few and checked on every build:

* The root holds `app.c` and, beside it, any other `.c` and `.h` files: plain C that the app module and every other module may use (see [Your own C code](#your-own-c-code)).
* `modules/` holds one folder per module, named after it. Each is flat (no subfolders but `tests/`, see [Testing](#testing), and `public/`, its static files, see [Static Files](#static-files)) and holds a `module.c`, plus any other `.c` and `.h` files, which only that module uses. An `export.h` beside `module.c` is the module's public interface and also exports the module for other apps (see [Exporting](#exporting)); every other header is private.
* Only `app.c` and a `module.c` declare `module(){...}`; every other `.c` file is plain C.
* `app.h` at the root, if there is one, is the app-wide header: Nerack includes it at the top of every file of the app (`app.c`, the root's plain C, every module's and override's files), so what it includes is every module's, with nothing to remember. Put the choices the whole app shares in it, such as the UI modules a shared layout is written for; a module still includes what only it uses.
  ```c
  // app.h
  #include <tailwind.h>
  #include <daisyui.h>
  ```
* A module folder's name is a C identifier, and it names the module, so names are unique by construction. No module takes the name of the app module (`app`), of a bundled module (`http`, `cookie_auth`, ...), or of a library in `vendor/`, or the names `overrides` and `nerack` (the core's, `nerack.h`).
* `overrides/` holds one folder per overridden module, laid out like a module folder (see [Modules and Composition](#modules-and-composition)).
* `tests/`, at the root and in a module or override folder, holds test scenarios, one folder each, and is never built or scanned for assets (see [Testing](#testing)).
* `public/`, `vendor/`, `output/`, and `data/` hold static files, prebuilt libraries, what `nerack build` produces, and the databases the app keeps (see [Databases](#databases); `nerack pin` adds `data/` to `.gitignore`). Nerack never looks in any other folder at the root, so documentation, scripts, or a `node_modules/` can sit beside the app.

A file that breaks a rule fails dev mode and `nerack build` with its path and the rule.

## Modules and Composition

A module is declared with `module(){...}` in `app.c` or in a module folder's `module.c`, and takes its name from where it sits: `app.c` declares `app`, `modules/todos/module.c` declares `todos`. A module owns its own resources, databases, migrations, routines, tasks, cron schedules, and event contracts. Each module sees its own assets and the app's; see [Assets](#assets).

A module is a self-contained system: every resource, database, routine, task, asset, and handler it declares belongs to the module, its steps use them by bare name, and no other module can use its databases, routines, tasks, assets, or handlers. Only two kinds of name cross module boundaries. Resources do, so modules can link and redirect to each other's pages, always naming the module: `{{url:todos:todos}}` in a template, `http_redirect("todos", "todos")` in a pipeline. [Events](#event-pipelines) do, carrying only the keys the publisher gives and each subscriber accepts; event names are global, so a subscriber names the event, never the module that publishes it. [Context](#context) keys belong to the run, not to a module: within a run, steps from every module read and write the same keys. A step from a bundled module resolves names in the module that provides it, not the caller's: `cookie_session()` called from `todos` loads the user through [auth](#auth), while `todos` itself cannot name `auth`'s database.

**Bundled** modules ship with Nerack (`http`, `auth`, `cookie_auth`, ...); **vendor** modules come prebuilt in `vendor/` (see [External Dependencies](#external-dependencies)); **app** modules are the project's own. To change a bundled or vendor module, override it: a folder in `overrides/` named after the module holds a `module.c`, and whatever that module declares patches the original. A resource replaces the original's resource with the same name and protocol (the whole resource, every verb, and it may change the URL); an asset replaces the original's asset with the same key and type; a routine, task, or cron schedule replaces the one with the same name, and a handler the one with the same code; anything new is added to the module. The override runs as that module, so its pipelines use the module's databases, routines, and assets, and its templates also see the app's assets, such as the app's `layout`. Everything that refers to the module's names (`{{url:cookie_auth:login}}`, `cookie_logged_in()`'s redirect to `login`) reaches the override.

```
├── layout.html
└── overrides/
    └── cookie_auth/ # overrides the bundled cookie_auth module
        ├── module.c # module(){ http("login", "/login", ...); }
        └── login.html # replaces the built-in login page: {{< layout}}...{{/layout}}
```

An override always wins over the original, whatever the load order. An override can replace one of the module's databases by declaring a database under the same key, with another engine of the same kind and any connection (see [auth](#auth) for moving users to Postgres); the module's queries then run against the replacement, so its migrations must create the tables they expect. An override can redeclare an event the original publishes, replacing its `gives()`, and the declaration in effect is checked like any other: a key some subscriber accepts must still be given, and each given key must be settable before one of the module's `emit()` steps. To override only assets, give the override an empty `module(){}`. Removing a definition from the override restores the original. Overrides are not logged; `nerack info` lists each one and whether it replaced or added an entry.

Every name a module references is checked at boot, before any request is served: each template key must have a matching asset, each database key a database of the kind the step queries (`sql_query()` takes only SQL databases), each routine key a routine, each task key a task, each resource and event name a resource or event. An unknown name fails the boot, as does a `{{url:}}` without its module, or any name for another module's database, routine, task, asset, or handler.

Every context key that a template, a SQL asset, or an interpolated field (a `.url`, a `.channel`, a header) reads is checked the same way: some earlier step of the pipeline that uses it must be able to set it. A step sets the keys it writes: its result key (`sql_query()`'s, `fetch()`'s, a render's), the unprefixed copies `validate()` makes, the join key of `join()`, and keys a bundled step sets, such as `user_id` from `cookie_logged_in()`; the module's key files (see [Assets](#assets)) and a task's or subscriber's `accepts()` keys are there from the start. A partial or a routine is checked against all the pipelines that use it together: each key it reads must be settable in at least one of them, so a layout can read a `title` that only some pages set. An error or repair pipeline can read any key the steps it covers set. A key nothing can set (a typo, or a key whose last writer was removed) fails the boot, naming the key and where it is read. `{{error:x}}`, `{{error_message:x}}`, and `{{error_code:x}}` need a `validate()` of `x` earlier in the pipeline (or a `run()`, which can set errors), `{{public:file}}` a file in `public/`, and a `server:` name one its protocol sets.

Each key has one writer in a run. A step whose keys are already set when the run reaches it does not run, and the value already there stands: that is how a key file, such as a test scenario's mock (see [Testing](#testing)), replaces the steps that set its key. Anywhere else a second writer is a mistake, such as a typo'd key or a `validate()` of a key that a query already set, so Nerack reports it. When an earlier writer always sets the key (a key file, or a step without `.if_context_key` or `.unless_context_key`), dev mode warns at boot, naming the step that never runs and what sets its key instead (`nerack info` lists them too), and `nerack build` fails. When the earlier writers are conditional, as in a chain of queries each behind its own `.if_context_key`, only the running app can tell, so dev mode checks as it runs: a step that has not run yet and is skipped because a conditional writer already set its key is listed after the request, with the unresolved names below, and fails a `nerack test` run. In production the first writer wins.

Names inside a section over a query's table are checked against the query's columns: its SQL is prepared, never run, the same for every engine. Dev mode and `nerack info` prepare it against each database's info copy, `<name>_info` beside it: its migrations without seeds or data, kept between runs so later runs apply only new migrations, and never the database itself; `nerack test` uses its own copies. A per-tenant database (`file:{{user_id}}_todo.db`) has one info copy, its connection written with `xxxx` for every name that has no value before a request (`xxxx_todo_info.db`; `env:` and `secret:` names keep their values), so its queries are checked too. A copy that cannot be opened, such as one on a Postgres server that is down, leaves its names to the render check. `nerack build` opens no database, so it leaves these names to dev and the tests. A name that is neither a column nor a key some step can set fails the boot like any other. What only the running app can know is checked in dev as it renders, for the app's own modules and overrides: names inside a section over a table from `fetch()` or `run()`, or from a query whose SQL has sections; a `.map_key` step's fields; and keys read after a `run()` or `run_worker()`, whose C code may set any key. Once such a name renders with a value, at any place that uses it, it is settled until the next reload; after each request, the console lists the names that request rendered with no value anywhere yet, with where each is read, and an HTML page shows them in its warnings badge. Across a test suite, `nerack test --report` fails if any such name is still unsettled after every run, whether it rendered without a value or never rendered at all (see [Testing](#testing)). `input:`, `client:`, and `cookie:` are request data, where a missing field, header, or cookie is normal, so they are never checked; [validate](#validate) is where a pipeline says what a request must carry. Every `env:` and `secret:` name must be set when the process starts (see [Configuration](#configuration)).

**`module()`**: declares a module, named after where its file sits (`app.c` → `app`, `modules/todos/module.c` → `todos`, `overrides/cookie_auth/module.c` → `cookie_auth`).
```c
// modules/todos/module.c
module(){
  // resources, databases, routines, tasks, subscribers ...
}
```

**`module(error(...), repair(...))`**: module-scoped error and repair handlers, written inside `module()`'s parentheses (see [Error and Repair Pipelines](#error-and-repair-pipelines)). They cover every pipeline in the same module; a resource's own `error()`/`repair()` take precedence over them for the same code.

**`asset_type(ext)`**: registers a file type the module's own steps read, inside `module()`. The [asset scan](#assets) then takes files ending in `.<ext>` in every module that includes this one, and at the root. Every bundled module declares its types this way (`http.h` registers `html`, `md`, and `json`); an app or vendor module declares its own the same way. Engine infixes are not types: `login.postgres.sql` is the `sql` type.
```c
module(){
  asset_type("yaml");
}
```

**`build_hook(hook)`**: registers a function that runs at build time for each module that includes this one (the app module, a module folder, an override), inside `module()`. Dev mode runs it on start and again when one of that module's assets changes; `nerack build` and exports run it once. The files it hands back are served as that module's [static files](#static-files), so `{{public:path}}` finds them. Tailwind CSS builds each module's stylesheet this way. The hook has the type `build_proc`, `bool hook(build_context const * b)`, and returns `false` after printing why it failed, which fails the start or the build. A `build_context` gives:
* `.command`: the running command's name, to start messages with.
* `.unit`: the name of the module being built.
* `.dir`: an empty working folder for this hook and module.
* `.minify`: whether to minify (`nerack build` and exports).
* `.assets(b, asset_proc, ctx)`: calls `asset_proc(module, key, variant, type, data, size, ctx)` (a `build_asset_proc`) once for every asset the module sees, as its lookup resolves it, with the module each belongs to; `variant` is an engine infix (`postgres` in `login.postgres.sql`) or `nullptr`.
* `.host_dir(module)`: the folder of a bundled module's build-time files, or `nullptr` when it has none.
* `.output(b, path, file)`: hands back `file`, written under `.dir`, to be served as `public/<path>`.

A hook's result depends only on that context, so Nerack keeps each build and skips the hook while its inputs are unchanged: the Nerack version, the module, `.minify`, and the content of every asset `.assets()` gives.
```c
static bool make_sitemap(build_context const * b){
  // read b->assets(...), write a file under b->dir, then:
  return b->output(b, "sitemap.xml", sitemap_path);
}

module(){
  build_hook(make_sitemap);
}
```

**Declarations** (`http()`, `nomadnet()`, `sqlite()`, `routine()`, `task()`, `cron()`, `publish()`, `subscribe()`, `module()`) take their name and fixed values first, then their parts, in any order: steps, verb pipelines (`pre()`, `get()`, `post()`, `put()`, `patch()`, `delete()`, `sse()`), handlers (`error()`, `repair()`), and key lists (`accepts()`, `gives()`, `migrations()`, `seeds()`). A part written twice adds to the first: two `get()` make one GET pipeline, the first's steps then the second's. A part a declaration does not take, such as `post()` in a `task()`, fails to compile. Inside a step's settings, a list is written with `strings(...)` (`.types`, `.data`) or `pairs(...)` (`.headers`).

Example: a complete module in `modules/blogs/module.c`. Nerack loads it as soon as the folder is in the project.

```c
#include <nerack.h>
#include <http.h>
#include <sqlite.h>

module(){
  sqlite(
    "blog_db",
    "file:blogs.db?mode=rwc",
    migrations("create_blogs_table", "create_comments_table")
  );

  http("blog", "/blogs/:id",
    get(...)
  );
}
```


## Context

Pipelines read from and write to a shared, scoped key-value store that lives for one pipeline run: a request, a task, a cron run, or an event delivery. Every step draws inputs from context and writes outputs back.

Unprefixed keys hold the values the app's steps write: query results, validated inputs, and computed values. Prefixed scopes hold everything else, so an unprefixed key never overwrites a value the app does not control:

* `input:xxx`: raw request parameters, written by the client.
* `client:xxx`: other client-written request data, such as headers.
* `cookie:xxx`: the app's own cookies, set with `http_cookies()`, whose signature verifies.
* `server:xxx`: request facts set by the server, such as the client's IP address.
* `env:xxx`: environment variables, for configuration.
* `secret:xxx`: secrets, which templates read only through `{{secret:name}}`.
* `error:xxx`: validation and error data.

`validate()` checks a value from any scope and copies it to its unprefixed name.

Keys are global to the pipeline run, and each has one writer: a step whose key is already set does not run, so a value is never replaced under a step that still needs it (see [Modules and Composition](#modules-and-composition) for how Nerack reports a second writer). A module's key files set their keys at the start of every run (see [Assets](#assets)).

Context holds data, never templates or SQL. Those are [assets](#assets), which live apart from context: every template and SQL asset reads its values from the same context, but nothing written to context can become a template or a query.

Values are strings, tables of records (query and fetch results), blobs (raw bytes: uploaded files and `BLOB` columns), or opaque values set from C. Templates see strings and tables; SQL also binds blobs; opaque values are invisible to both. See [context helpers](#context-helpers) in the Imperative API.

## Assets

An asset is a file of a type that a step of the app reads. Each module registers the types its steps read, with [`asset_type()`](#modules-and-composition): the core `.txt` (`text()`) and the key files `.key.json`, `.key.csv`, and `.key.txt` (context values, below), `http.h` `.html` and `.md` (`html()`) and `.json` (`json()`), `nomadnet.h` `.mu` (`micron()`), and `sql.h` `.sql` (queries, migrations, and seeds; every SQL engine's header, such as `sqlite.h`, includes it). A module's files are assets only of the types the modules it includes read, so a module that includes no SQL engine has no `.sql` assets, and an app without `nomadnet.h` embeds no `.mu` files. The root's assets are seen by every module, so they are of every type any module reads. Every other file, such as a SQLite database, a C header, or a test script, is never an asset. Each asset is available by key to the modules that can see it (see below).

The scan reads the root's own files, `modules/`, and `overrides/`, and never looks in dotfiles and dot-folders (`.git/`, `.gitignore`, `.clangd`, `.nerack/`, and `.build/`, where Nerack builds) or any other folder at the root, `public/` (served as-is, see [Static Files](#static-files)) and `vendor/` (prebuilt libraries, see [External Dependencies](#external-dependencies)) included.

Everything else the scan skips is listed in `.nerackignore` files. The root one holds a block that [`nerack pin`](#setup) writes for its version of Nerack, skipping documentation and agent files (`README*`, `CHANGELOG*`, `CONTRIBUTING*`, `LICENSE*`, `COPYING*`, `NOTICE*`, `CLAUDE*`, `AGENTS*`, `GEMINI*`). Leave the block as it is and add your own lines below it; pin never touches them. To scan a file the block skips, bring it back below the block (`!README.md`). Add a `.nerackignore` to any folder to skip more. It uses `.gitignore` syntax and applies to its folder and everything below it, with patterns relative to that folder. A pattern skips the files it matches; a pattern starting with `!` brings back a file that a `.nerackignore` higher up skipped. A skipped `.c` file is not built. Skipped files never reach the production binary.

```
# modules/todos/.nerackignore
drafts/
*.draft.html
!README.md
```

An asset's key is the filename's basename, the part before the first dot; the rest of the name says which step reads it. Each step looks only among its own file types, so every step has its own namespace:

* `text()` reads `<key>.txt`
* `html()` reads `<key>.html` or `<key>.md`, a Markdown asset that renders as HTML (both in one folder fail the boot)
* `micron()` reads `<key>.mu`
* `sql_query()` and a database's `migrations()`/`seeds()` read `<key>.sql`, or `<key>.<engine>.sql` when the database is that engine (see [sql_query](#sql_query))
* `json()` reads `<key>.json`
* `<key>.key.json`, `<key>.key.csv`, and `<key>.key.txt` are no step's: each is the value of the context key `<key>` (below)

One key can name a different file for each step: `html("todo", ...)` renders `todo.html`, `micron("todo", ...)` renders `todo.mu`, and `sql_query({"todos_db", "todo", ...})` runs `todo.sql`. A `{{> partial}}` or `{{< parent}}` reference resolves in the namespace of the step rendering the enclosing template, so `todo.html` with `{{> layout}}` pulls in `layout.html` and `todo.mu` pulls in `layout.mu`. In `html()`, a partial may be HTML or Markdown, and each renders as its own type: `{{> post}}` in `post_page.html` includes `post.md` converted to HTML, and an `.html` partial inside a `.md` asset is inserted as HTML, never read as Markdown.

Assets and [context](#context) never mix. A step's template key always names an asset; the values the asset interpolates always come from context. A value written to context, by `validate()`, a query, a cookie, or `context_set_string()`, never becomes a template or SQL, and an asset never shows up as a context value: in a template, `{{todos}}` is the context key `todos`, not `todos.html`. So template keys and context keys never collide: `html("todos", "todos_s")` reads `todos.html` even when context also holds a `todos` value. A template key with no matching asset fails at boot (see [Modules and Composition](#modules-and-composition)).

A module looks up an asset in its own folder first, then among the app's assets at the root, then among the assets of the bundled and vendor modules it includes. The app module looks at the root, then the bundled and vendor modules. So assets beside `app.c` belong to the app module and are seen by every module, while assets in a module's folder belong to that module alone; an asset in a module's folder with the same key and type as one at the root wins for that module. A module never sees another module's folder (see the tree in [Project Layout](#project-layout)).

A template can also be declared in code instead of a file, with [`text_template()`](#text_template), [`sql_template()`](#sql_template), [`html_template()`, `markdown_template()`, and `json_template()`](#html_template-markdown_template-and-json_template), or [`micron_template()`](#nomadnet). A declared template is the file it stands for in every other way. Key files are always files.

A key file is a value for the context key it is named after: every pipeline of a module that sees it starts with that key set. It is never rendered. The part after `.key.` is its format:
* `<key>.key.json` is a table: an array of objects (columns in the first row's key order, every row with the same keys; `null` is an empty column). Numbers and booleans keep their type, so [`json()`](#html-and-json) writes them bare. It is JSONC: comments and trailing commas are allowed. Anything else fails the boot, naming the file.
* `<key>.key.csv` is a table: the first row names the columns, and each row after it is a record. Every value is a string; use `.key.json` for a number or boolean that `json()` should write bare.
* `<key>.key.txt` is a string: the file's contents.

```
# languages.key.csv
code,name
en,English
fr,Français
```
It is seen as any asset is: `languages.key.csv` at the root sets `languages` in every app module, and in a module's folder only in that module. A step that would set the same key does not run, which dev mode warns about and `nerack build` rejects (see [Modules and Composition](#modules-and-composition)), so a key file holds values no step produces, such as fixed lists, and in a test scenario it replaces the steps that set its key (see [Testing](#testing)). The same holds for a key a task or subscriber `accepts()`: the key file is set first, so the value passed for it is the one that does not apply.

A bundled or vendor module ships its own assets and sees only those, never the app's; to replace one, or to give it one it expects the app to provide, put a file with the same key and type in an override module's folder (see [Modules and Composition](#modules-and-composition)).

In dev, the scan is live: editing an asset reloads that file into every module holding it, and saving a `.c` file recompiles it and reloads its module (a root library: every module, since each uses the root libraries). A production build runs the scan once and embeds every module's assets, override modules' included, in the single production binary, where each module finds them under the same keys as in dev.

## Templates

Templates are Mustache assets, rendered by [`text()`](#text) in the core and by each protocol's render steps: `html()` and `json()` from [http](#http), `micron()` from [nomadnet](#nomadnet). The language and helpers below are shared by all of them, and by SQL assets (see [sql_query](#sql_query)). The full Mustache base spec is supported except dot notation: `{{a.b}}` does not work; use `{{#a}}{{b}}{{/a}}`.

Base-spec features:
- **Interpolation**: `{{name}}` (escaped for the output: HTML in `html()`, a JSON value or string contents in `json()`, Micron markup in `micron()`, none in `text()`), `{{{name}}}` or `{{&name}}` (unescaped).
- **Sections**: `{{#name}}...{{/name}}` renders when true (see [Conditionals](#conditionals) for the rule) and iterates over tables.
- **Inverted sections**: `{{^name}}...{{/name}}` renders when false.
- **Comments**: `{{! ignored }}`.
- **Set delimiters**: `{{=<% %>=}}`.
- **Partials**: `{{> name }}` inlines the asset `name` from the namespace of the step rendering the enclosing template (in `html()`, an `.html` or `.md` asset, each rendered as its own type), rendered against the current scope. A partial or parent with no matching asset fails the render with its name and where it was looked for; it never renders as empty.
- **Layout inheritance**: `{{< parent}}{{$block}}override{{/block}}{{/parent}}` renders `parent` with each `{{$block}}default{{/block}}` block replaced by the override. Any asset declaring blocks can be a parent.

A page fills only the blocks it names; the rest keep their defaults, so an empty `{{$head}}{{/head}}` lets one page add its own stylesheet or script:
```html
<!-- layout.html -->
<html>
  <head>
    <title>{{$title}}Todos{{/title}}</title>
    {{$head}}{{/head}}
  </head>
  <body>{{$body}}{{/body}}</body>
</html>

<!-- todos.html -->
{{< layout}}
  {{$head}}<link rel='stylesheet' href='{{public:todos.css}}'>{{/head}}
  {{$body}}{{#todos}}{{> todo_item}}{{/todos}}{{/body}}
{{/layout}}
```

A key that is missing, `nullptr`, or holds a value templates cannot render (a blob, or an opaque value) renders as empty. Sections follow the [truthiness rule](#conditionals) of step conditions: a section on a blob is true, and on a missing key or an opaque value false. Missing keys are normal (`{{^user}}` on a signed-out page) and are not logged; a value templates cannot render is logged to the console and telemetry.

Templates hold no logic: a section only tests whether a value is true, so every comparison is made before the render and the template tests its result. Compute a flag in the query when it comes from the row itself, since SQL's `0`/`1` are already false and true, and in [`run()`](#run) when it needs more than one result or C. Name it after the question the template asks (`is_owner`, `is_overdue`). A table needs no flag for its empty state, since a zero-row table is false.
```sql
select id, title, owner_id = {{user_id}} as is_owner, due_at < unixepoch() as is_overdue
from todos
```
```html
{{#todos}}
  <li {{#is_overdue}}class='overdue'{{/is_overdue}}>{{title}} {{#is_owner}}<button>delete</button>{{/is_owner}}</li>
{{/todos}}
{{^todos}}<p>No todos yet</p>{{/todos}}
```

Built-in helpers use `{{helper:args}}` syntax. Arguments are colon-separated, in order; each can be a literal or a context key. Helpers treat their arguments as templates treat keys: an argument whose key is not set (no such `input:` parameter, no error on the field, a missing field for `date:`) renders as empty or false without a log line, since a missing value is normal; an argument that is set but unusable (`precision:` on a value that is not a number, `date:` on one that is not an integer) renders as empty and is logged to the console and telemetry.

**`{{precision:field:N}}`**: format a numeric value with N decimal places. C formats the same way with [`precision_string()`](#formatting).
```html
<p>Total: ${{precision:total:2}}</p>
```

**`{{date:field:format_key}}`**: format a timestamp in Unix seconds, in UTC, with the strftime pattern held in the context key `format_key` (never a literal). Names such as `%b` and `%A` are in English, and a value that is not an integer is unusable. Most queries return a date already formatted (`strftime('%Y-%m-%d', created_at, 'unixepoch')`); use `date:` when a query returns the raw timestamp because a step works with it, and compute anything else, such as "2 days ago", in `run()` as a plain string. C formats the same way with [`date_string()`](#formatting).
```c
text_template("day_format",
  "%b %d, %Y"
);
```
```c
text("day_format", "day_format"),
```
```html
<p>Due {{date:due_at:day_format}}</p>
```

**`{{input:field}}`**: raw, unvalidated request parameter from the `input` scope. Used to repopulate form fields after a validation error.
```html
<input name='title' value='{{input:title}}'>
```

**`{{secret:name}}`**: a secret from the `secret` scope (see [Configuration](#configuration)), the only way a template, or any field that interpolates, reads one; a plain `{{name}}` never renders a secret. Use it where a secret must be sent, such as an outbound header or a database connection; it renders whatever it is given, so keep it out of pages.
```c
fetch({fetch_get, "https://api.example.com/items", "items_data",
  .headers = pairs({"Authorization", "Bearer {{secret:api_key}}"})})
```

**`{{error:field}}`**: truthy when `field` has an error. Used as a Mustache section to conditionally render markup.
```html
{{#error:title}}
  <span class='error'>invalid</span>
{{/error:title}}
```

**`{{error_message:field}}`**: human-readable message for a field error, from `validate()`'s message or from `error_set()`.
```html
<span>{{error_message:title}}</span>
```

**`{{error_code:field}}`**: error code associated with a field error (e.g. `400`, `404`).
```html
<p>Code: {{error_code:title}}</p>
```

**`{{url:module:resource}}`**: resolve a resource to its URL. The first two segments are always the module and the resource; anything after them is arguments. Always name the module, even your own, so a template links the same way wherever it renders: in its own module, or as a layout or partial shared by several. Bundled resources are named the same way (`{{url:cookie_auth:login}}`). `:params` in the URL pattern are read from the current scope by matching key names, so the same helper works per row inside a section. Extra `:key=value` arguments become query parameters, and a bare `:key` argument takes its value from the current scope.

The name is looked up among the resources of the protocol the template renders for: `http()` for `html()` and `json()`, `nomadnet()` for `micron()`. Only those protocol templates take `{{url:}}`; in a `text()` or SQL asset, or in a step's field, it fails the boot. A pipeline that needs one of the app's URLs as a value, such as a link in an email or the address an identity provider sends the visitor back to, gets it with [`http_url()`](#http_url).
```html
<a href='{{url:todos:todos}}'>All</a> <!-- /todos -->

<a href='{{url:activity:activity}}'>Activity</a> <!-- a resource in the activity module -->

{{#todos_data}}
  <a href='{{url:todos:todo}}'>{{title}}</a> <!-- /todos/5, filled per row -->
{{/todos_data}}

<a href='{{url:todos:todos:filter=done}}'>Done</a> <!-- /todos?filter=done -->

<a href='{{url:todos:org_todo}}'>Open</a> <!-- /orgs/{{org}}/todos/{{id}}, every slot filled from scope -->
```

**`{{method:verb}}`**: emits a hidden `_method` field so an HTML form, which can only send GET or POST, reaches a `put`, `patch`, or `delete` pipeline (see [HTTP Pipelines](#http-pipelines) for which overrides the router accepts). A form that posts to `post()` needs no helper. Micron uses it for every non-GET verb; see [nomadnet](#nomadnet).
```html
<form method='post' action='{{url:todos:todos}}'>
  <input name='title'>
  <button>Add</button>
</form>

<form method='post' action='{{url:todos:todo}}'>
  {{method:delete}} <!-- <input type='hidden' name='_method' value='delete'> -->
  <button>Delete</button>
</form>
```
JavaScript clients such as Datastar and htmx send the real method and need no helper: `@delete('{{url:todos:todo}}')`.

**`{{public:filename}}`**: resolve a file in `public/` to a cache-busted URL (content checksum + immutable cache headers). See [Static Files](#static-files).
```html
<link rel='stylesheet' href='{{public:styles.css}}'>
```

## Pipeline Steps

Steps are the units of work in a pipeline. Each one receives the current context, acts on it, and passes control to the next. All steps accept `.if_context_key`/`.unless_context_key` for [conditional execution](#conditionals), and `.map_key`/`.map_row_key` for concurrent fan-out across rows of a context table (see [Iteration](#iteration)).

* [validate](#validate)
* [join](#join)
* [run](#run)
* [run_worker](#run_worker)
* [emit](#emit)
* [run_routine](#run_routine)
* [queue_task](#queue_task)
* [fetch](#fetch)
* [text](#text)

A module-level declaration sits with them, since it declares the assets `text()` reads: [text_template](#text_template).

Database queries are covered under [sql_query](#sql_query). These steps behave identically under every protocol. The remaining steps ship with a module and are documented alongside it. Any step works anywhere a step is accepted, as long as its module is `#include`d. A step's module need not match the protocol handling the request; `datastar()` called from an `nomadnet()` pipeline patches an `http()` resource's `sse()` channel the same as it does from an `http()` pipeline.

### validate

Checks context values against regex patterns and, on success, copies each to its unprefixed name: `validate({"input:title", ...})` gives `title`, `validate({"client:user_agent", no_html_valid})` gives `user_agent`, `validate({"server:method", ...})` gives `method`. An unprefixed key is checked in place. Request parameters (query string, form body, URL params, and a JSON body's top-level keys) arrive as `input:name`. On failure, errors land in `error:name` and `err_invalid` (400) triggers the nearest [error/repair pipeline](#error-and-repair-pipelines). All validations in one call complete before the error fires, so all errors are available together for form re-rendering.

Built-in regex macros are defined in `nerack.h`, with `url_valid`, `ipv4_valid`, `no_html_valid`, and `hex_color_valid` added by `http.h`. Patterns use libc regex (POSIX extended, `regcomp` with `REG_EXTENDED`): use bracket classes like `[0-9]`, since `\d` is not supported. Define your own the same way: `#define sku_valid "^[A-Z]{3}-[0-9]{4}$"`.

**`.context_key` *(by order)***: context key to validate, with its scope prefix (`input:title`).
```c
validate({.context_key = "input:title", .regex = "^[^[:space:]]+$", .error_message = "required"})
```

**`.regex` *(by order)***: regex pattern, or a built-in validator macro.
```c
validate({.context_key = "input:email", .regex = email_valid, .error_message = "bad email"})
```

**`.error_message` *(by order)***: human-readable error shown via `{{error_message:name}}`.
```c
validate({.context_key = "input:age", .regex = integer_valid, .error_message = "must be a number"})
```

**`.optional`**: skip validation when the parameter is absent.
```c
validate({.context_key = "input:filter", .regex = "^(active|done)$", .optional = true})
```

**`.default_value`**: default value injected when the parameter is absent.
```c
validate({.context_key = "input:page", .regex = integer_valid, .default_value = "1"})
```

**`.types`** / **`.max_bytes`**: checks for an uploaded file (see Request data under [http](#http)) in place of `.regex`. `.types` lists the allowed types, compared against the type sniffed from the file's contents, never the client's claim; `.max_bytes` caps its size. On success the file's one-row table is copied to its unprefixed name like any field.
```c
validate({"input:avatar", .types = strings("image/png", "image/jpeg"), .max_bytes = 2000000, .error_message = "a PNG or JPEG up to 2 MB"})
```

Combined:
```c
validate(
  {.context_key = "input:email", .regex = email_valid, .error_message = "must be a valid email"},
  {.context_key = "input:title", .regex = not_empty_valid, .error_message = "cannot be empty"},
  {.context_key = "input:page", .regex = integer_valid, .error_message = "must be a number", .default_value = "1"},
  {.context_key = "input:filter", .regex = "^(active|done)$", .error_message = "must be 'active' or 'done'", .optional = true},
  {.context_key = "input:username", .regex = user_valid, .error_message = "3–32 letters, digits, or _, starting with a letter"}
)
```

For checks beyond regex (uniqueness, cross-field rules, lookups), pair `validate()` with a query and `run()`:
```c
validate({.context_key = "input:username", .regex = user_valid, .error_message = "3–32 letters, digits, or _, starting with a letter"}),
sql_query({"users_db", "find_username", "existing"}),
run(^(){
  table_handle rows = context_get_table("existing");
  if (rows && table_length(rows) > 0)
    error_set("username", (error){err_invalid, "already taken"});
})
```

**Built-in validators:**
- Strings: `not_empty_valid`, `alpha_valid`, `alphanumeric_valid`, `slug_valid`, `no_html_valid` *(http.h)*
- Numbers: `integer_valid`, `positive_integer_valid`, `float_valid`, `percent_valid`
- Identity: `email_valid`, `uuid_valid`, `user_valid`
- Dates & times: `date_valid`, `time_valid`, `datetime_valid`
- Web *(http.h)*: `url_valid`, `ipv4_valid`, `hex_color_valid`
- Codes: `zip_valid`, `phone_valid`, `cron_valid`
- Security: `token_valid`, `base64_valid`
- Boolean: `bool_valid`, `yes_no_valid`, `on_off_valid`

### join

Nests records from one context table into each matching record of another, like a SQL JOIN in memory. Useful when records come from separate databases or queries. After the step, each outer record gains a new field holding its matched inner records.

**`.parent_context_key` *(by order)***: outer table whose records receive nested children.
```c
.parent_context_key = "projects"
```

**`.parent_field_key` *(by order)***: field on the outer table to match against.
```c
.parent_field_key = "id"
```

**`.child_context_key` *(by order)***: inner table whose records get nested.
```c
.child_context_key = "todos"
```

**`.child_field_key` *(by order)***: field on the inner table that points at the outer.
```c
.child_field_key = "project_id"
```

**`.parent_child_join_key`**: new field on outer records holding the matched inner records. Defaults to the child table name.
```c
.parent_child_join_key = "todos"
```

Combined:
```c
join("projects", "id", "todos", "project_id")
```

Example: a blog post and its comments, fetched by two concurrent queries on one database, nested with `join()`, and rendered as one structure:

**`blog.html`**
```html
<article>
  {{#blog}}
    <h1>{{title}}</h1>
    <div>{{content}}</div>
    <h2>Comments</h2>
    <ul>
      {{#comments}}
        <li>{{body}}</li>
      {{/comments}}
    </ul>
  {{/blog}}
</article>
```

```c
http("blog", "/blogs/:id",
  get(
    validate({"input:id", positive_integer_valid}),

    // Fetch both concurrently: one sql_query() call, two items
    sql_query(
      {"blog_db", "get_blog", "blog"},
      {"blog_db", "get_comments", "comments"}
    ),

    // Nest each comment into its matching blog record
    join("blog", "id", "comments", "blog_id"),

    // Enter {{#blog}} first; after join(), comments lives inside each blog record
    html("blog", "blog_s"),
    http_response("blog_s")
  )
);
```

Context shape at each step:

```
after sql_query(): { blog: [{id, title, content}],
                        comments: [{id, blog_id, body}, ...] } // two sibling tables

after join(): { blog: [{id, title, content,
                         comments: [{id, blog_id, body}, ...]}] } // nested inside blog
```

### run

`run()` calls a C block inline, on the request's own thread, with access to context through the [Imperative API](#imperative-api). It is where business logic and data shaping live: enriching query results, aggregating, transforming data between steps, and setting flags for [conditional](#conditionals) downstream steps. A flag that comes from a row's own columns is simpler in the query (see [Templates](#templates)); `run()` is for the ones that need several results or C. Use it for short, non-blocking work, and call `error_set()` to trigger an error/repair pipeline. Use `run_worker()` instead when the body would block or take long, stalling every request that thread serves.

**`.call` *(by order)***: the block to run. This one attaches each challenger's opponent id, so the template can render two voting forms with the right winner/loser pairing:
```c
run(^(){
  table_handle const t = context_get_table("challengers");
  record_handle const p0 = table_get(t, 0);
  record_handle const p1 = table_get(t, 1);
  record_set_string(p0, "opponent_id", record_get_string(p1, "id"));
  record_set_string(p1, "opponent_id", record_get_string(p0, "id"));
})
```

To reuse logic across pipelines, put it in a named C function and call that from the block:
```c
run(^(){ assign_opponents(); })
```

Inside blocks and the functions they call, context, memory, errors, tables, and records are manipulated through the [Imperative API](#imperative-api).

Keep each `run()` small, and break a longer job into several steps. Each step is traced as its own span with its own log line, an error raised in it takes effect when that step finishes, a [repair](#error-and-repair-pipelines) reruns only the failed step, and a [task](#tasks) resumes from it after a crash. So there is no logging call: the steps are the log. Output written to `stdout` and `stderr` reaches the same logs as Nerack's own; use it only as a last resort, when one step must report something its span cannot show, never instead of splitting the job.

### run_worker

`run_worker()` takes the same block as `run()` but is for blocking or CPU-bound work: external C libraries, blocking I/O, heavy computation. The work runs on a shared pool of worker threads, so the request's own thread keeps serving others; the pipeline resumes when the call returns.

**`.call` *(by order)***: the block to run on the shared thread pool. This one renders Markdown through an external C library and frees its buffer when the run ends:
```c
run_worker(^(){
  char * const raw = third_party_render_md(context_get_string("markdown"));
  defer_free(raw);
  context_set_string("html", raw);
})
```

**`.queue`**: name of a queue. Calls on the same queue run one at a time, in the order they were made, still on the thread pool; calls on other queues, or with no queue, run alongside them. Use it for a library that is not thread-safe: put every call into it on one queue, and no lock is needed. Queues are per process.
```c
run_worker(^(){ render_markdown(); }, .queue = "cmark")
```

### emit

Triggers an internal pub/sub event that the module declared with `publish()`. Subscribers in other modules react in their `subscribe()` pipelines, with no direct dependency on the emitter. Requires `#include <pubsub.h>`. See [Event Pipelines](#event-pipelines).

**`.event_key` *(by order)***: the event's name, as declared in this module's `publish()`; a module can emit only the events it publishes.
```c
emit("todo_created")
```

### run_routine

Runs a named routine inline, as if its steps sat in the calling pipeline: it shares the caller's context, so the keys it sets are there for the next steps. A step that fails inside it resolves through the caller's handlers, then the module's, as it would inline. The routine must be defined with `routine(name, { ... })` in the same module. See [Routines](#routines).

**`.routine_key` *(by order)***: name of a defined routine.
```c
run_routine("recount_todos")
```

### queue_task

Queues a named task: a durable background job; the calling pipeline continues immediately. The task starts with the keys in its `accepts()`, copied from the caller's context. A background worker picks up queued tasks and runs them, checkpointing after each step, so a crash mid-task resumes where it stopped. Requires `#include <task.h>`, which keeps tasks in its database, `task_db`. The task must be defined with `task(name, ...)` in the same module. See [Tasks](#tasks).

**`.task_key` *(by order)***: name of a defined task.
```c
queue_task("notify_new_todo")
```

### fetch

Makes one or more HTTP requests and stores responses in context. JSON parses into tables and records (nested tables for nested JSON); plain-text responses are stored as strings. Like `sql_query()`, multiple items in one step run concurrently.

By order: first value is the `.method`, second the `.url`, third the `.context_key` for the response. `fetch({fetch_get, "https://api.dev/now", "weather"})` is the same as spelling all three fields out.

The response status lands in `fetch_code`, a table with one row per item (one per row with `.map_key`), in item order, each row's `fetch_code` field holding that response's status. A 4xx or 5xx response raises a `fetch_error`, 1000 plus the status (`fetch_not_found` is 1404, `fetch_unauthorized` 1401); its body still lands in `.context_key`, so an API's error details can be read. Redirects are followed, up to 10 in a row, and `fetch_code` holds the final response's status: a 307 or 308 repeats the method and body, any other redirect continues as a GET without a body, and `Authorization` and `Cookie` headers are dropped once a redirect leaves the original scheme, host, and port. When no usable response arrives the code is 16xx: `fetch_timeout` (1601), `fetch_refused` (1602), `fetch_dns` (1603), `fetch_tls` (1604), `fetch_too_many_redirects` (1605). These codes never collide with the app's own: a remote 404 reaches a `fetch_not_found` handler, not the `http_not_found` page, and a code without a name works as its number (`{1418, {...}}`). As with any step of several items, a repair reruns only the items that failed. Left unhandled, a fetch error is answered as `500` (see [Error and Repair Pipelines](#error-and-repair-pipelines)).
```c
fetch({fetch_get, "https://api.weather.dev/now", "weather"}),
// error(fetch_not_found, ...), error(fetch_timeout, ...)
// repair(fetch_unauthorized, run(^(){ refresh_token(); }))
```

**`fetch_error` codes:** `fetch_bad_request` 1400, `fetch_unauthorized` 1401, `fetch_forbidden` 1403, `fetch_not_found` 1404, `fetch_conflict` 1409, `fetch_too_many_requests` 1429, `fetch_internal` 1500, `fetch_bad_gateway` 1502, `fetch_unavailable` 1503, `fetch_gateway_timeout` 1504, `fetch_timeout` 1601, `fetch_refused` 1602, `fetch_dns` 1603, `fetch_tls` 1604, `fetch_too_many_redirects` 1605.

**`.method` *(by order)***: HTTP method. Defaults to `fetch_get`. Values: `fetch_get`, `fetch_post`, `fetch_put`, `fetch_patch`, `fetch_delete`.
```c
fetch({.url = "https://api.dev/charge", .context_key = "r", .method = fetch_post})
```

**`.url` *(by order)***: request URL; supports `{{interpolation}}`. As in [`http_redirect_external()`](#http_redirect-http_redirect_external-and-http_reroute), values after the `?` are percent-encoded and values before it are inserted as written.
```c
fetch({.url = "https://api.weather.dev/forecast?city={{city}}", .context_key = "w"})
```

**`.context_key` *(by order)***: context key for the response.
```c
fetch({.url = "https://api.weather.dev/now", .context_key = "weather"})
```

**`.headers`**: array of name/value pairs.
```c
fetch({.url = "https://api.dev/me", .context_key = "r", .headers = pairs({"Authorization", "Bearer {{token}}"})})
```

**`.body_key`**: context key whose string is sent as the request body, rendered by a step like any other string: JSON by [`json()`](#html-and-json), text by [`text()`](#text).
```c
json("charge", "charge_j"), // charge.json: {"amount": {{total}}, "order": {{order_id}}}
fetch({.url = "https://api.dev/charge", .context_key = "receipt", .method = fetch_post, .body_key = "charge_j", .mime = mime_json})
```

**`.mime`**: the request body's content type, as in [`http_response()`](#http_response). Values: `mime_html`, `mime_text`, `mime_event_stream`, `mime_json`, `mime_javascript` (default `mime_text`).
```c
fetch({.url = "https://api.dev/log", .context_key = "r", .method = fetch_post, .body_key = "log_s"})
```

**`.if_context_key` / `.unless_context_key`** *(per item)*: conditionally include or skip individual requests while running others concurrently.
```c
fetch(
  {.url = "https://api.weather.dev/now", .context_key = "weather"},
  {.url = "https://api.quotes.dev/random", .context_key = "quote", .if_context_key = "show_quote"}
)
```

Combined, single request:
```c
fetch({.url = "https://api.payments.dev/charge",
  .context_key = "receipt",
  .method = fetch_post,
  .body_key = "order_j",
  .mime = mime_json,
  .headers = pairs({"Authorization", "Bearer {{api_key}}"},
    {"Idempotency-Key", "{{order_id}}"})
})
```

Combined, concurrent fan-out:
```c
fetch(
  {.url = "https://api.weather.dev/now?city={{city}}", .context_key = "weather"},
  {.url = "https://api.news.dev/headlines?topic={{topic}}", .context_key = "news"},
  {.url = "https://api.quotes.dev/random", .context_key = "quote"}
)
```

### text

Renders a plain-text Mustache template asset into context: `text("greeting", ...)` reads `greeting.txt`. Output is plain text, so `{{x}}` is not HTML-escaped. Use it for plain-text responses, email bodies, and any other string built from context.

**`.template_key` *(by order)***: asset to render.
```c
text(.template_key = "greeting", .context_key = "greeting_s")
```

**`.context_key` *(by order)***: context key to write the rendered output to.
```c
// greeting.txt: hello {{name}}
text("greeting", "greeting_s"),
http_response("greeting_s", .mime = mime_text)
```

### text_template

Declares a plain-text template asset in code. `text_template()` is declared at module level, like `routine()`. `text_template("greeting", ...)` registers the asset that `greeting.txt` would, as if the file sat beside the module's `.c` file, so `text()`, partials, overrides, and the boot check treat it as that file. A declaration and a file with the same key in the same folder fail the boot.

**`.template_key` *(by order)***: asset key.
```c
text_template(.template_key = "greeting",
  .template = "hello {{name}}"
);
```

**`.template` *(by order)***: template source. It is code: pass a string literal, never a context value.
```c
text_template("greeting",
  "hello {{name}}"
);
```

## Conditionals

Every step accepts `.if_context_key` and `.unless_context_key`, naming a context variable. They work for any context value: validated inputs, query results, framework flags like `is_htmx`, or flags set from `run()`.

A value is false when the key is missing or holds `nullptr`, `""`, `"0"`, `"false"`, a table with no rows, an opaque value, or a secret (which only `{{secret:name}}` and C read); anything else is true. Only C sees opaque values, so to branch on C state, have the `run()` also set a string flag (`context_set_string("has_conn", "1")`). Template sections use the same rule. A SQLite boolean (`0`/`1`) or a `bool_valid` input works directly in either.

**`.if_context_key`**: context key; the step runs only when its value is true.
```c
html("fragment", "frag_s", .if_context_key = "is_htmx")
```

**`.unless_context_key`**: context key; the step runs only when its value is false.
```c
html("full_page", "page_s", .unless_context_key = "is_htmx")
```

For multi-state branching, set context flags from `run()`, then key downstream steps off them:

```c
run(^(){ classify_todo(); }),
html("urgent_confirmation", "urgent_s", .if_context_key = "is_urgent"),
http_response("urgent_s", .if_context_key = "is_urgent"),
html("standard_confirmation", "standard_s", .unless_context_key = "is_urgent"),
http_response("standard_s", .unless_context_key = "is_urgent")
```

## Iteration

`.map_key` and `.map_row_key` run a step once per row of a context table, all rows concurrently, like multiple items in `sql_query()` or `fetch()`. With a `.context_key`, results are collected into a table aligned with the input, one entry per row. They differ in how each row reaches the step body: `.map_key` puts the row's fields in scope as bare `{{interpolations}}`; `.map_row_key` binds the row as a single-row table under a named key.

**`.map_key`**: name of a context table to iterate over. The row's fields land in scope as bare interpolations.
```c
// One request per row in `users`, all concurrent.
// Each row's `id` fills the URL; responses collected into `profiles`, aligned with `users`.
fetch({fetch_get, "https://api.users.dev/{{id}}", "profiles", .map_key = "users"})
```

**`.map_row_key`**: context key under which the current row is exposed as a single-row table. Pairs with `.map_key`. The row's fields are inside it, reached with `{{#todo_d}}{{id}}{{/todo_d}}`, not bare. Needed when a step reads the row as a table rather than as bare fields, such as a template shared with a page that walks a table with `{{#todo_d}}`.
```c
// Render each row of `todos` through `todo_card.html`, all concurrent.
// `.map_row_key = "todo_d"` presents the current row as the single-row table `todo_d`.
// Results are collected into `cards`, aligned with `todos`.
html("todo_card", "cards", .map_key = "todos", .map_row_key = "todo_d")
```

## Imperative API

Functions called from `run()`/`run_worker()` blocks (and the functions they call) to read and write context, format values, allocate memory, raise errors, and manipulate tables, records, and blobs.

* [context helpers](#context-helpers)
* [formatting](#formatting)
* [memory](#memory)
* [errors](#errors)
* [tables](#tables)
* [records](#records)
* [blobs](#blobs)

### context helpers

Read, write, and test context keys.

**`context_get_string(name)`**, **`context_get_table(name)`**, **`context_get_blob(name)`**, **`context_get_opaque(name)`**: return the value of `name` as a `string`, `table_handle`, `blob_handle`, or `void*`, or `nullptr` if absent. Each reads the kind its matching `context_set_*()` writes (query and JSON numbers and booleans are strings); reading a key that holds another kind fails the run with `err_internal`, naming the key and both kinds. A table from `context_get_table()` is the one in context, not a copy: changing its records changes them for every later step.
```c
table_handle todos = context_get_table("todos");      // a query result
string title = context_get_string("title");            // a validated input
blob_handle avatar = context_get_blob("avatar_bytes");
```

**`context_set_string(name, value)`**: writes a string to `name`, exposing it to downstream steps, templates, and SQL.
```c
context_set_string("title", "New title");
```

**`context_set_table(name, table)`**: writes a table to `name`, so templates can iterate it with `{{#name}}` and steps like `json()` and `join()` can read it.
```c
context_set_table("active_users", active);
```

**`context_set_blob(name, blob)`**: writes raw bytes to `name`, which SQL binds as a `BLOB` and `http_file_response()` can send. A `blob` is `{data, size}`; uploads and `BLOB` query columns produce the same type, so `context_get_blob()` or `record_get_blob()` reads either. Make a new blob with [`blob_new()`](#blobs).
```c
context_set_blob("thumbnail", blob_new(thumb, thumb_size));
```

**`context_set_opaque(name, ptr)`**: writes an opaque value (any pointer) to `name`, for passing C data between `run()` steps. Only C sees it: templates, SQL, and step conditions treat it as absent, and it does not survive a task's checkpoint (see [Tasks](#tasks)).
```c
context_set_opaque("parsed_config", cfg);
```

### formatting

The template helpers that format a value, for C: each is the code behind its helper, so a `run()` formats exactly as a template does. Each returns a string in the run's memory. A `nullptr` value gives `""`, and a value that is set but unusable gives `""` and is logged, as the helper renders it.

**`precision_string(value, places)`**: `value` with `places` decimal places, as [`{{precision:}}`](#templates) renders it.
```c
string total = precision_string(context_get_string("total"), 2);   // "12.50"
```

**`date_string(value, pattern)`**: a timestamp in Unix seconds, in UTC, with the strftime `pattern`, as [`{{date:}}`](#templates) renders it. Names such as `%b` are in English, and a value that is not an integer is unusable.
```c
context_set_string("due_label", date_string(context_get_string("due_at"), "%b %d, %Y"));
```

### memory

Memory for the run, and deferred cleanup of pointers from other libraries. Both are released when the run ends.

**`alloc(bytes)`**: returns a buffer of the run's memory, reclaimed automatically when the run ends.
```c
void *buf = alloc(256);
```

**`defer_free(ptr)`**: schedules `free()` for a pointer returned by an external library. Runs when the run ends.
```c
void *out = third_party_alloc(256);
defer_free(out);
```

Combined:
```c
run_worker(^(){
  char *url = alloc(512);
  build_signed_url(url, 512, context_get_string("path"));
  context_set_string("signed_url", url);

  char *raw = third_party_render_md(context_get_string("markdown"));
  defer_free(raw);
  context_set_string("html", raw);
})
```

### errors

Raise field-scoped errors from `run()` to trigger error/repair pipelines. Keys land in the `error:name` scope, visible to templates as `{{error:name}}`, `{{error_code:name}}`, and `{{error_message:name}}`.

**`error_set(name, err)`**: associates an error with `name`, under `error:name`, and triggers the nearest [error or repair pipeline](#error-and-repair-pipelines). It does not stop the block: the whole step finishes, then the handler runs, so code after `error_set()` still executes. Return from the block when nothing after it should run.
```c
error_set("token", (error){ err_invalid, "token has expired" });
```

**`error_get(name)`**: returns the `error` set on `name` as an `error const *`, or `nullptr` when there is none, like the `context_get_*()` getters.
```c
error const * const e = error_get("token");
if (e) context_set_string("token_message", e->message);
```

Combined:
```c
run(^(){
  string token = context_get_string("token");
  if (!token || strlen(token) < 16) {
    error_set("token", (error){
      err_invalid,
      "token must be at least 16 characters"
    });
  }
})
```

### tables

Tables are ordered collections of records, the shape `sql_query()` produces and `fetch()` parses JSON into. Use these to build derived results.

**`table_new()`**: returns an empty table in the run's memory.
```c
table_handle t = table_new();
```

**`table_length(t)`**: returns the number of records in `t`. An absent table (`nullptr`, as `context_get_table()` returns for a key with no value) is an empty one: its length is 0.
```c
size_t n = table_length(context_get_table("todos"));
```

**`table_get(t, i)`**: returns the record at index `i`, or `nullptr` if out of range or `t` is absent.
```c
record_handle first = table_get(context_get_table("todos"), 0);
```

**`table_add(t, r)`**: appends `r` to `t`. The record is shared, not copied: a record taken from another table is then in both, and changing it shows in both. `table_remove()` takes it out of one table only.
```c
table_add(t, record_new());
```

**`table_remove(t, i)`**: removes the record at index `i`.
```c
table_remove(t, 0);
```

Combined:
```c
run(^(){
  table_handle source = context_get_table("raw_users");
  table_handle active = table_new();
  for (size_t i = 0; i < table_length(source); i++) {
    record_handle u = table_get(source, i);
    string status = record_get_string(u, "status");
    if (status && strcmp(status, "active") == 0) {
      table_add(active, u);
    }
  }
  context_set_table("active_users", active);
})
```

### records

Records are name-value bags, the shape of one row from `sql_query()` or one object from `fetch()`. A field holds a string, a nested table (as `join()` and nested JSON produce), a blob, or an opaque value, with the same rules as [Context](#context).

**`record_new()`**: returns an empty record in the run's memory.
```c
record_handle r = record_new();
```

**`record_get_string(r, name)`**, **`record_get_table(r, name)`**, **`record_get_blob(r, name)`**, **`record_get_opaque(r, name)`**: return the field `name` of `r`, or `nullptr` if the field or `r` is absent (an absent record, such as `table_get()` past the end, has no fields), with the same kinds and rules as the [`context_get_*()`](#context) getters.
```c
string title = record_get_string(r, "title");
```

**`record_set_string(r, name, value)`**, **`record_set_table(r, name, table)`**, **`record_set_blob(r, name, blob)`**, **`record_set_opaque(r, name, ptr)`**: write a field on `r`, with the same types and visibility as the matching [`context_set_*()`](#context). A nested table is walkable as `{{#name}}` inside the record's section.
```c
record_set_string(r, "title", "New title");
record_set_table(r, "tags", tags);
record_set_blob(r, "data", blob_new(bytes, size));
record_set_opaque(r, "raw", parsed);
```

**`record_remove(r, name)`**: removes `name` from `r`. On an absent record, it and the `record_set_*()` setters do nothing.
```c
record_remove(r, "draft");
```

Combined:
```c
run(^(){
  table_handle todos = context_get_table("todos");
  for (size_t i = 0; i < table_length(todos); i++) {
    record_handle t = table_get(todos, i);
    string title = record_get_string(t, "title");
    if (title && strlen(title) > 40) {
      record_set_string(t, "is_long", "1");
    }
  }
})
```

### blobs

A blob is raw bytes, `{data, size}`, the type uploads and `BLOB` query columns produce. Build new blobs with `blob_new()`.

**`blob_new(data, size)`**: returns a `blob_handle` holding `{data, size}` in the run's memory. It does not copy `data`, which must outlive the run (`alloc`, `defer_free`, or bytes already in context).
```c
unsigned char * const thumb = alloc(thumb_size);
make_thumbnail(context_get_blob("avatar"), thumb, thumb_size);
context_set_blob("thumbnail", blob_new(thumb, thumb_size));
```

## Error and Repair Pipelines

When a step fails, execution halts and Nerack looks for a handler matching the error code. It checks the pipeline's own `error()`/`repair()` handlers first (a resource's, task's, schedule's, or subscriber's), then its module's, written in `module()`, and uses the first match. A resource handler takes precedence over the module's for the same code.

Errors are terminal: a request's error handler sends the response, and every error handler ends the run. Repairs are resumable: they fix the context, then the failed step runs again and the pipeline continues from there. In a step with several items, only the items that failed run again; the others keep their results. Each failure gets one repair: if the step fails again with the same code, resolution goes to errors. A repair only fixes context and never sends a response, and a step that fails inside a repair pipeline goes straight to errors. Repairs resolve first; if no matching repair is found, resolution falls through to errors. Unhandled errors fall through to Nerack's internal handler. When the code is an HTTP error status (400 to 599), it renders the template asset named after the code in the protocol's format (`404.html` for [http](#http), `404.mu` for [nomadnet](#nomadnet)), or sends the error message as plain text when there is no such asset, with that code as the status. Any other code, such as an app's own `723` or a [`fetch()`](#fetch) failure, is answered as `500` the same way (`500.html`, `500.mu`). Every unhandled error also surfaces in the console and telemetry with its real code.

The `error` scope is shared across `validate()` failures and `error_set()` calls: `{{error:name}}`, `{{error_code:name}}`, `{{error_message:name}}`. The raw input value remains in `input:name` for re-rendering forms.

**Resource-scoped (`error()` / `repair()` parts):**
```c
http("todos", "/todos",
  post( ... ),
  error(http_not_found,
    html("404", "not_found_s"),
    http_response("not_found_s")
  ),
  error(http_bad_request,
    html("form", "form_s"),
    http_response("form_s")
  ),
  repair(http_unauthorized, run(^(){ refresh_session_token(); }))
);
```

**Module-scoped (`error()` / `repair()` in `module()`):**
```c
module(
  error(http_internal,
    html("500", "error_s"),
    http_response("error_s")
  ),
  error(http_not_found,
    html("404", "not_found_s"),
    http_response("not_found_s")
  ),
  repair(http_unauthorized, run(^(){ refresh_session_token(); }))
){
  // ... resources ...
}
```

Error codes are integers. `nerack.h` names the ones the core raises: `err_invalid` (400, from `validate()`), `err_unauthorized` (401), `err_forbidden` (403, from the [CSRF](#http-pipelines) check), `err_not_found` (404, from `.error_on_empty`), and `err_internal` (500, an unhandled failure). They share HTTP's numbers, and each protocol presents them its own way. `http.h` aliases them as `http_bad_request`, `http_unauthorized`, `http_forbidden`, `http_not_found`, and `http_internal`, so either name works in an `http()` resource. `nerack.h` also names the codes [`fetch()`](#fetch) raises, `fetch_error`: 1000 plus the remote status for an error response (`fetch_not_found` is 1404), and 16xx when no response came back (`fetch_timeout` 1601). Define your own for domain-specific errors outside those ranges, e.g. `#define err_quota_exceeded 723`.

## Databases

Each database engine is a module. Activate one by `#include`ing its header (`#include <sqlite.h>`), then register one or more databases with `<engine>(...)`. A SQL engine's header includes `sql.h`, which holds what every SQL engine shares: `migrations()` and `seeds()` (below), the [`sql_query()`](#sql_query) step, and [`sql_template()`](#sql_template). A database key names one database in its module, whatever its engine. Migrations and seeds are forward-only and index-based: they run in the order listed, each applied once, with new ones appended to the end. Both are tracked in a `nerack_meta` table. A database opens when a query first needs it (a per-tenant database when its tenant first queries it), never all at boot, and its pending migrations and seeds are applied then.

Multi-tenant databases use `{{interpolation}}` in the connection. One pipeline can query several databases, of any engines; see [join](#join) for combining their results.

**Database key** *(first)*: identifier referenced by the first value of `sql_query()` steps.

**Connection** *(second)*: engine-specific connection string. Supports `{{interpolation}}` for multi-tenancy.

**`migrations(...)`**: SQL migration entries, applied once each in order. Each entry names a SQL asset (`<key>.sql`).

**`seeds(...)`**: SQL seed entries, applied once each in order. Each entry names a SQL asset (`<key>.sql`).

Combined:
```c
#include <sqlite.h>

sqlite("blog_db", "file:{{user_id}}_blog.db?mode=rwc",
  migrations("create_blogs_table", "create_comments_table"),
  seeds("seed_blogs")
);
```

### sql_query

`sql_query()` queries a database of any SQL engine: the step names a database key, and the database behind it decides the engine, so replacing a database with another SQL engine (an override moving SQLite to Postgres) leaves the pipelines unchanged. By order: first value is the database `.database_key`, second is the `.template_key` naming the SQL asset (`<key>.sql`), third is the `.context_key` for the result table (even single-row results are tables). Multiple items in one step run concurrently.

SQL assets are templates like any other: sections, inverted sections, partials, comments, and helpers all work as in [Templates](#templates). The difference is interpolation: each `{{value}}` becomes a prepared-statement placeholder bound to that value, never text spliced into the SQL; `{{{value}}}` and `{{&value}}` bind the same way. A value absent from the current scope binds as SQL `NULL`, not an empty string. A table binds as one list of its rows' first column, ready-made for `IN`, whatever its row count; an empty table is an empty list. A blob binds as a `BLOB`, and a `BLOB` column comes back as a blob.
```sql
-- get_todos.sql
select * from todos
where user_id = {{user_id}}
{{#filter}}and status = {{filter}}{{/filter}}

-- get_todos_by_ids.sql: ids is a table, so this is in (?, ?, ...)
select * from todos where id in ({{ids}})
```

A section over a table repeats its SQL once per row, with the row's fields in scope. Wrapped in a transaction, that inserts many rows atomically:
```sql
-- add_tags.sql
begin;
{{#tags}}
insert into tags (todo_id, name) values ({{todo_id}}, {{name}});
{{/tags}}
commit;
```

When SQL differs between engines, give a variant the engine's name between the key and `.sql`: with `get_todos.sql` and `get_todos.postgres.sql` beside each other, a Postgres database runs the second and every other engine the first. A variant for an engine the app never uses is never run. Migrations and seeds pick their variant the same way. In an override, a file without the engine name still replaces the module's variants for every engine.
```sql
-- create_todos_table.sql
create table todos (id integer primary key autoincrement, title text not null);

-- create_todos_table.postgres.sql
create table todos (id bigint generated always as identity primary key, title text not null);
```

Each item runs its whole SQL asset atomically and in isolation: its statements never interleave with other queries. A transaction therefore lives inside one asset: put `BEGIN`/`COMMIT` in the SQL. If a statement fails, or the script ends with a transaction still open, it is rolled back before the step raises its error. A transaction cannot span steps or items; concurrent items are independent of each other, so work that must be atomic belongs in one asset. When a script has several statements, the result table is the last statement that returns rows (a final `SELECT` or `RETURNING`).

**`.database_key` *(by order)***: database name, matching the name a `<engine>(...)` was registered with.
```c
sql_query({.database_key = "todos_db", .template_key = "get_todos", .context_key = "todos_data"})
```

**`.template_key` *(by order)***: SQL asset to run; `"get_todos"` runs `get_todos.sql`.
```c
sql_query({.database_key = "todos_db", .template_key = "get_todos", .context_key = "todos_data"})
```

**`.context_key` *(by order)***: context key for the result table. Optional; omit it when the result is not needed (e.g. an insert without `RETURNING`).
```c
sql_query({.database_key = "todos_db", .template_key = "create_todo"}) // no result captured
sql_query({.database_key = "todos_db", .template_key = "get_todos", .context_key = "todos_data"}) // result under "todos_data"
```

**`.error_on_empty`**: when true, raise `err_not_found` (404) if the query affects/returns zero rows (in a multi-statement script, the last statement that returns rows). Default false.
```c
sql_query({.database_key = "todos_db", .template_key = "get_todo", .context_key = "todo", .error_on_empty = true})
```

**`.if_context_key` / `.unless_context_key`** *(per item)*: conditionally include or skip individual queries while running the others concurrently.
```c
sql_query(
  {.database_key = "db", .template_key = "get_todos", .context_key = "todos_data"},
  {.database_key = "db", .template_key = "get_urgent", .context_key = "urgent", .if_context_key = "show_urgent"}
)
```

Combined:
```c
sql_query(
  {.database_key = "todos_db", .template_key = "get_todos", .context_key = "todos_data"},
  {.database_key = "todos_db", .template_key = "get_todo", .context_key = "todo", .error_on_empty = true},
  {.database_key = "todos_db", .template_key = "get_urgent", .context_key = "urgent", .if_context_key = "show_urgent"}
)
```

### sql_template

Declares a SQL asset in code. `sql_template()` is declared at module level, like `routine()`. `sql_template("count_todos", ...)` registers the asset that `count_todos.sql` would, as if the file sat beside the module's `.c` file, so `sql_query()` steps, `migrations()`, `seeds()`, partials, overrides, and the boot check treat it as that file. A declaration and a file with the same key in the same folder fail the boot.

**`.template_key` *(by order)***: asset key.
```c
sql_template(.template_key = "count_todos",
  .template = "select count(*) as n from todos where user_id = {{user_id}}"
);
```

**`.template` *(by order)***: SQL source. It is code: pass a string literal, never a context value.
```c
sql_template("count_todos",
  "select count(*) as n from todos where user_id = {{user_id}}"
);
```

**`.engine`**: declares the variant for one engine, as `<key>.<engine>.sql` would (see [sql_query](#sql_query)). Default none: the asset serves every engine.
```c
sql_template(.template_key = "count_todos",
  .template = "select count(*)::int as n from todos where user_id = {{user_id}}",
  .engine   = "postgres"
);
```

### Engines

SQLite, the bundled engine, keeps its databases as files in `data/` under the working directory (`file:todo.db` is `data/todo.db`: in the project in dev, in `/data` in the Docker image), owned by the one Nerack process that serves the app; that process scales across the machine's cores with its reactor and worker counts. To share data across several processes or machines, use a networked engine instead (see [Scaling](#scaling)).

Any other engine is added as its own module the same way, registering `<engine>(...)`. A SQL engine's header includes `<sql.h>`, so it takes the same `migrations()` and `seeds()` and is queried with the same [`sql_query()`](#sql_query); only the connection and the SQL dialect are engine-specific. An engine that is not SQL declares its own config and provides its own steps; `sql_query()` on one of its databases fails the boot. The shape an added engine takes:

```c
#include <postgres.h> // postgres("...", "postgres://...", ...); sql_query({...});
#include <mysql.h> // mysql("...", "mysql://...", ...); sql_query({...});
#include <duckdb.h> // duckdb("...", "duckdb:analytics.db", ...); sql_query({...});
#include <redis.h> // redis("...", "redis://...", ...); redis_get(...), redis_set(...);
```

## Event Pipelines

Internal pub/sub for cross-module communication. The publisher does not know who listens; the subscriber does not know who emits. Adding a subscriber means adding a new module with a `subscribe(...)` call; the publisher does not change. Activate with `#include <pubsub.h>` in any module that publishes or subscribes.

Event names are global: an event is a fact about the app (`todo_created`, `order_placed`), not an address, so a subscriber names only the event, never the module that publishes it, and a publisher can move to another module without breaking any subscriber. Each event has one publisher: two modules publishing the same name, or a subscriber to a name no module publishes, fail the boot. A module can emit only events it publishes.

The keys an event carries are its contract. The publisher lists them in `gives()`; each subscriber lists the ones it uses in `accepts()`, and its pipeline starts with only those. Both sides are checked against each other at boot, so a change on one side fails the build until the other side matches: a subscriber accepting a key the publisher does not give fails, so removing or renaming a key that a subscriber uses fails, while adding a key, or removing one nobody accepts, changes nothing for the subscribers. A key the publisher gives must be settable before at least one of its `emit()` steps. A subscriber that only needs to know the event happened accepts nothing. An accepted key is like any other context key: it may be unset when the subscriber runs, because the emitting run did not have it, or because the event was queued by an older build before the publisher gave it. A subscriber that needs a key starts with a [`validate()`](#validate) of it, so a missing one fails through the subscriber's handlers. To add a key subscribers will rely on, ship the publisher first, then the subscribers.

Events are durable. When a publisher is declared, `pubsub` keeps every event until it is delivered, in its database `pubsub_db` (SQLite in `data/`); if the process crashes, undelivered events replay on the next boot, or within about 30 seconds on another instance sharing `pubsub_db`, so a subscriber runs at least once per event and should be idempotent. Delivery is asynchronous: subscribers run shortly after `emit()`, never inside the run that emitted, so a redirect or response that follows `emit()` cannot rely on a subscriber having run. To keep them elsewhere, such as in a Postgres shared by several processes, override the module and declare `pubsub_db` with another engine, whose migrations create the same tables (see [Modules and Composition](#modules-and-composition)):
```c
// overrides/pubsub/module.c
#include <nerack.h>
#include <postgres.h>

module(){
  postgres("pubsub_db", "{{secret:events_database_url}}", migrations("create_events_table"));
}
```

**`publish(event, gives(...))`**: declares an outbound event contract. First value is the event's name; `gives()` lists the context keys it carries, copied from the emitting run.
```c
publish("todo_created",
  gives("user_id", "title")
);
```

**`subscribe(event, accepts(...), steps...)`**: registers a subscriber pipeline for an event, by its name. `accepts()` lists the keys it uses, each one the publisher gives; the pipeline starts with only these.
```c
subscribe("todo_created",
  accepts("user_id", "title"),
  sql_query({"activity_db", "insert_activity"})
);
```

**`emit(event)`**: a pipeline step that fires the event (see [emit](#emit)).
```c
emit("todo_created")
```

**`error()` / `repair()`** *(per subscriber)*: each `subscribe(...)` can declare its own handlers, resolved the same way as resource pipelines (the subscriber's own handlers, then its module's). See [Error and Repair Pipelines](#error-and-repair-pipelines).
```c
subscribe("todo_created",
  accepts("user_id", "title"),
  sql_query({"activity_db", "insert_activity"}),
  error(err_internal, run(^(){ log_subscriber_failure(); }))
);
```

Combined:
```c
// modules/todos/module.c: publisher
module(){
  publish("todo_created",
    gives("user_id", "title")
  );
  publish("todo_deleted",
    gives("user_id", "todo_id")
  );

  http("todos", "/todos",
    post(
      validate({"input:title", not_empty_valid}),
      sql_query({"todos_db", "insert_todo"}),
      emit("todo_created"),
      http_redirect("todos", "todos")
    )
  );
}

// modules/activity/module.c: subscriber
module(){
  subscribe("todo_created",
    accepts("user_id", "title"),
    sql_query({"activity_db", "insert_created_activity"})
  );
  subscribe("todo_deleted",
    accepts("user_id", "todo_id"),
    sql_query({"activity_db", "insert_deleted_activity"})
  );
}
```

## Routines

A routine is a named, reusable group of steps, defined inside a module with `routine(name, steps...)` and run with [`run_routine("name")`](#run_routine) from any pipeline in the same module. It runs inline, as if its steps sat in the calling pipeline: it reads the caller's context and its writes stay there, so a key it sets is there for the caller's next steps. A routine can call others, but never itself, directly or through another.

Since a routine shares its caller's context, its keys follow the caller's checks (see [Modules and Composition](#modules-and-composition)): every key it reads must be settable at at least one place that runs it.

**Routine key** *(first)*: routine name, run with `run_routine("name")`. The steps follow it.
```c
routine("count_todos",
  sql_query({"todos_db", "count_todos", "count_d"})
);
// in a pipeline: run_routine("count_todos"), html("summary", "summary_s")
```

A routine is also how several steps share one condition or iteration: `run_routine()` takes the step options, so `run_routine("flag_urgent", .if_context_key = "is_urgent")` runs all of `flag_urgent`'s steps only when `is_urgent` is set.

A routine has no handlers of its own: a step that fails inside it resolves as it would inline, through the calling pipeline's `error()`/`repair()`, then the module's. A repair the routine always needs goes in the module, where it covers every pipeline that can run the routine. See [Error and Repair Pipelines](#error-and-repair-pipelines).

## Tasks

A task is a durable background job, defined inside a module with `task(name, ...)` and started with [`queue_task("name")`](#queue_task), which returns at once: the caller continues while a worker runs the task. A cron schedule, declared with [`cron(name, schedule, ...)`](#cron), runs its steps the same way each time it fires, with no caller. Both require `#include <task.h>`.

Tasks are durable: `task` keeps them in its database `task_db` (SQLite in `data/`; move it like `pubsub_db`, from `overrides/task/module.c`) and checkpoints context after each step, so a crash mid-task resumes at the step where it stopped on the next boot, or within about 30 seconds on another instance sharing `task_db`. Scheduled runs are tasks too, so they are durable the same way. A resumed task keeps what it already did: steps that finished do not run again, and their results stand. The rest runs with the app as deployed now, its code, templates, and SQL alike, so a deploy between the crash and the resume takes effect from where the task stopped; a step whose own code changed since then counts as new and runs. A checkpoint stores strings, tables, and blobs; opaque values are dropped, so a resumed task has only those a later step sets again. The step that was running at the crash runs again on resume, so each step runs at least once: make steps with outside effects idempotent, for example by sending an `Idempotency-Key` header with a stable id in `fetch()`.

Any pipeline, a task's or a cron schedule's included, can call `run()`, `run_worker()`, `run_routine()`, and `queue_task()`.

### task

**Task key** *(first)*: task name, started with `queue_task("name")`. The task's steps follow it.
```c
task("notify_new_todo",
  accepts("title"),
  json("notify", "notify_j"), // notify.json: {"text": {{title}}}
  fetch({fetch_post, "https://api.push.dev/notify", .body_key = "notify_j", .mime = mime_json})
);
```

**`accepts(...)`**: the keys `queue_task()` copies from the caller's context into the task's, under the same names. A task starts with only these (and its module's key files, as every pipeline does), so its checkpoints hold only what it needs; without `accepts()` it takes nothing from the caller. Every key the task reads must be one it accepts or one its own steps set, and each key it accepts must be settable before at least one of its `queue_task()` steps.

**`error()` / `repair()`** *(per task)*: the task's own handlers, then its module's. See [Error and Repair Pipelines](#error-and-repair-pipelines).
```c
task("send_invoice",
  accepts("invoice_id"),
  fetch({fetch_post, "https://api.billing.dev/invoices/{{invoice_id}}/send"}),
  repair(fetch_unauthorized, run(^(){ refresh_billing_token(); }))
);
```

### cron

Runs its steps on a schedule, each run a durable task like any other. There is no caller, so a run starts with only its module's key files, as every pipeline does.

If the app was down when one or more runs were due, the schedule runs once at boot, not once per missed run. If its previous run is still queued or running when the schedule fires, that run is skipped and logged.

Several instances of an app can share `task_db` on a networked engine such as Postgres (moved from `overrides/task/module.c`). Each one runs every schedule, and `task_db` records which instance claimed each run, so a scheduled run fires once across all of them.

**Cron key** *(first)*: the schedule's name, shown in logs and `nerack info`; an override replaces a schedule by declaring one with the same name.

**Schedule** *(second)*: standard five-field cron schedule. The steps to run follow it.
```c
cron("daily_digest", "0 8 * * *",
  sql_query({"todos_db", "digest"}),
  emit("digest_ready")
);
```

**`error()` / `repair()`**: the schedule's own handlers, then its module's.

To run the same steps on several schedules, put them in a routine and run it from each:
```c
routine("digest",
  sql_query({"todos_db", "digest"})
);
cron("morning_digest", "0 8 * * *", run_routine("digest"));
cron("friday_digest", "0 20 * * 5", run_routine("digest"));
```

## Protocols

Each protocol is a module. `http` is the reference implementation and the one most apps include; `nomadnet` serves Reticulum destinations from the same pipeline model. An app can run several protocols at once, sharing databases, routines, and events between them, and a single pipeline can cross protocols; see [Pipeline Steps](#pipeline-steps).

Protocols are hypermedia-first: resources return rendered documents (HTML, Micron) whose links and forms drive the next request, even on protocols like NomadNet that lack those semantics natively.

### Pipeline composition

A request runs the resource's `pre()` steps first, then the verb pipeline. Cross-cutting setup such as session loading, tenant resolution, and access checks goes in `pre()`, where it runs ahead of every verb on that resource. A pipeline that finishes without sending a response gets an empty success response from its protocol (an empty `200` for HTTP), so a pipeline whose real output goes elsewhere, such as a `datastar()` patch over SSE, needs no response step.

```c
// modules/todos/module.c: session loads, resources require login
#include <nerack.h>
#include <http.h>
#include <sqlite.h>
#include <cookie_auth.h>

module(){
  http("todos", "/todos",
    pre(cookie_logged_in(), cookie_session()),
    get(
      sql_query({"todos_db", "get_todos", "todos_data"}),
      html("todos", "todos_s"),
      http_response("todos_s")
    ),
    post(
      validate({"input:title", not_empty_valid}),
      sql_query({"todos_db", "create_todo"}),
      http_redirect("todos", "todos")
    )
  );

  http("todo", "/todos/:id",
    pre(cookie_logged_in(), cookie_session(), validate({"input:id", positive_integer_valid})),
    delete(
      sql_query({"todos_db", "delete_todo", .error_on_empty = true}),
      http_redirect("todos", "todos")
    )
  );
}
```

For `DELETE /todos/5` the steps run in this order: the resource's `pre()` steps (`cookie_logged_in()`, `cookie_session()`, `validate({"input:id", ...})`), then the verb pipeline (`sql_query({"todos_db", "delete_todo", .error_on_empty = true})`, `http_redirect("todos", "todos")`).

### http

Activate with `#include <http.h>`. It provides the resource/pipeline model (`http()`), HTTP verbs, response, headers and cookies, redirect and reroute, resource URLs, SSE, and HTML/Markdown/JSON rendering. `html()` renders HTML and Markdown, and `json()` JSON, all with Mustache; see [Templates](#templates). Pipelines render HTML on the server, forms follow POST-redirect-GET, and live updates arrive as [Datastar](#datastar) or [htmx](#htmx) patches over SSE. `json()` and `.mime = mime_json` serve JSON to API clients or as a backend-for-frontend (BFF) for single-page apps.

Its settings (see [Configuration](#configuration)):

| Variable | Default | Purpose |
|---|---|---|
| `PORT` | `3000` | HTTP listening port, in dev mode, tests, and production alike, unless HTTPS is on. |
| `APP_URL` | `http://localhost:<PORT>` in dev and tests; `https://` plus the first of `TLS_DOMAINS` when set | The app's public scheme and host, such as `https://myapp.example`, which [`http_url()`](#http_url) puts in front of a resource's path. Required in production once the app uses `http_url()`, unless `TLS_DOMAINS` is set. |
| `TLS_DOMAINS` | none | Comma-separated host names to serve HTTPS for, with certificates Nerack gets and renews from Let's Encrypt. See [HTTPS](#https). |
| `TLS_CERT_FILE`, `TLS_KEY_FILE` | none | A certificate and its key (PEM) to serve HTTPS with, instead of `TLS_DOMAINS`. See [HTTPS](#https). |
| `HTTP_REACTOR_COUNT` | `1` | HTTP reactor threads, all on the same port. One serves many thousands of connections; raise it only for heavy HTTP traffic. |
| `TRUSTED_PROXIES` | none | Comma-separated addresses and CIDR ranges whose `X-Forwarded-For` is trusted for `server:client_ip`. |
| `MAX_UPLOAD_BYTES` | `10485760` (10 MB) | Largest accepted file upload. |

It also reads the secret `cookie_secret` (see [http_headers and http_cookies](#http_headers-and-http_cookies)).

#### HTTPS

A production app serves plain HTTP on `PORT` by default, for a reverse proxy or load balancer in front to terminate TLS. A single instance can serve HTTPS itself instead:

* **`TLS_DOMAINS`**: set it to the app's host names (`TLS_DOMAINS=myapp.example,www.myapp.example`), point their DNS at the server, and Nerack gets a certificate from Let's Encrypt on its first start and renews it before it expires, with no restart. It keeps the certificate and its account in `data/tls/`, so back that up with the databases.
* **`TLS_CERT_FILE` and `TLS_KEY_FILE`**: a certificate you already have, in PEM. Nerack picks up a renewed file on its own within the hour.

Either way the app listens on 443 for HTTPS and on 80, which redirects to HTTPS (and answers Let's Encrypt's checks), and `PORT` no longer applies. Binding those ports needs root or the `CAP_NET_BIND_SERVICE` capability. Browsers get HTTP/2 over TLS. Dev mode and `nerack test` ignore these settings and always serve plain HTTP on `PORT`.

Run several instances behind a load balancer that terminates TLS, with these settings unset: certificates belong to one process.

#### HTTP Pipelines

Nerack is resource-based, not route-based. Each `http(...)` defines a named resource and URL with HTTP verb pipelines. `{{url:module:resource}}`, `http_redirect()`, `http_url()`, and `http_reroute()` all identify the target by resource name and read its `:params` from the current scope by matching key names. Templates, `http_redirect()`, and `http_url()` always name the module; `http_reroute()` takes a resource of its own module, since it runs in-process. Names are per module and per protocol: two modules can each have a `home`, and so can an `http()` and an `nomadnet()` resource in one module. URL patterns are not: two `http()` resources with the same pattern fail the boot, unless one overrides the other. Path specificity is automatic: exact matches (`/todos/active`) take priority over parameterized matches (`/todos/:id`) regardless of definition order.

Clients select a verb with the request method, and a `_method` parameter, in the form or the URL, can override it with a pipeline no less safe than that method: a POST, already a write, can select `put`, `patch`, or `delete`, and a GET, a read, only `sse`, the other read. So a GET never runs a write, and no link, prefetch, or cross-site page can trigger one. HTML forms, limited to GET and POST, reach `put`, `patch`, and `delete` with a `_method` field on a POST, which `{{method:verb}}` emits; SSE clients connect with a GET to `{{url:module:resource:_method=sse}}` (see [Templates](#templates)). Any other `_method` is ignored, and the request runs its own method's pipeline.

**CSRF.** State-changing requests (POST, PUT, PATCH, DELETE) are accepted only when the browser marks them same-origin (`Sec-Fetch-Site`, falling back to `Origin`), and session cookies are `SameSite=Lax`. Forms, Datastar, and htmx need no token or hidden field. A client that is not a browser, such as an API client, a server calling the app, or a test tool like Hurl, sends neither header by default, so its state-changing requests are rejected unless it sends an `Origin` header matching the app's own origin. A rejected request is answered `http_forbidden` (403) before any pipeline runs, with `403.html` when the app has one.

**Request data.** Each request puts these keys in context:

* `server:client_ip`: the client's IP address. Behind a proxy, it is read from `X-Forwarded-For` only when the request comes from an address listed in `env:trusted_proxies`.
* `server:method`, `server:path`, `server:url`: the request method, path, and full URL.
* `client:<name>`: each request header, named in lowercase with `-` as `_` (`client:user_agent`). The client writes these, so check them with [validate](#validate) before relying on them, and never authorize on them.
* `cookie:<name>`: each cookie the app set with [http_cookies](#http_headers-and-http_cookies) whose signature verifies (`cookie:session`); tampered or unknown cookies are dropped.
* `input:<field>` for each file in a multipart form: a one-row table with `name` (the client's filename, untrusted), `type` (sniffed from the contents), `size` (bytes), and `data` (the bytes, as a blob). The body streams into memory that is released when the run ends; nothing touches disk. Uploads larger than `env:max_upload_bytes` (default 10 MB) fail with `err_invalid` and `error:<field>` set. Text fields in the same form arrive as ordinary `input:` strings. Validate the file with `.types`/`.max_bytes`, then store `data` in a database:
```sql
-- save_avatar.sql
{{#avatar}}
insert or replace into avatars (user_id, name, type, data)
values ({{user_id}}, {{name}}, {{type}}, {{data}});
{{/avatar}}
```
Serve it back with [http_file_response](#http_file_response). Large files belong in object storage, reached with `fetch()`, rather than in the database.

**Resource key** *(first)*: resource name, unique among the module's `http()` resources, used by `{{url:module:resource}}`, `http_redirect()`, `http_url()`, and `http_reroute()`.
```c
http("todos", "/todos", get( ... ));
```

**URL** *(second)*: URL pattern. Supports `:params`.
```c
http("todo", "/todos/:id", get( ... ));
```

**`pre(...)`**: shared steps that run before every verb pipeline on the resource.
```c
http("todo", "/todos/:id",
  pre(validate({"input:id", positive_integer_valid, "must be a number"})),
  get( ... ),
  delete( ... )
);
```

**`get(...)` `post(...)` `put(...)` `patch(...)` `delete(...)`**: verb pipelines: ordered steps that transform a request into a response.
```c
http("todos", "/todos",
  get(
    sql_query({"db", "get_todos", "todos_data"}),
    html("todos", "todos_s"),
    http_response("todos_s")
  ),
  post(
    validate({"input:title", not_empty_valid}),
    sql_query({"db", "create_todo"}),
    http_redirect("app", "todos")
  )
);
```

**`sse(channel, ...)`**: persistent SSE channel. The first value is the channel name (supports `{{interpolation}}`); the connect steps, if any, follow it. Clients connect with a GET to `{{url:module:resource:_method=sse}}` (`/todos?_method=sse`); `pre()` runs before the connect steps, as it does for any verb.
```c
http("todos", "/todos",
  sse("todos",
    sql_query({"db", "get_todos", "todos_data"}),
    http_sse(.event = "initial"),
    http_sse(.data = strings("{{id}} {{title}}"), .map_key = "todos_data")
  )
);
```
`http_sse()` writes the components you pass straight to the connection, so a record can be built across calls: the `event:` line here, then one `data:` line per row from the call with `.map_key`.

**`error(code, ...)` / `repair(code, ...)`**: resource-scoped error and repair pipelines. See [Error and Repair Pipelines](#error-and-repair-pipelines).
```c
http("todos", "/todos",
  post( ... ),
  error(http_bad_request,
    html("form", "form_s"),
    http_response("form_s")
  )
);
```

Combined:
```c
http("todo", "/todos/:id",
  pre(validate({"input:id", positive_integer_valid, "must be a number"})),
  get(
    sql_query({"todos_db", "get_todo", "todo", .error_on_empty = true}),
    html("todo", "todo_s"),
    http_response("todo_s")
  ),
  patch(
    validate({"input:title", not_empty_valid, "required"}),
    sql_query({"todos_db", "update_todo"}),
    http_redirect("app", "todo")
  ),
  delete(
    sql_query({"todos_db", "delete_todo"}),
    http_redirect("app", "todos")
  ),
  sse("todo:{{id}}", http_sse(.event = "ready")),
  error(http_not_found,
    html("404", "not_found_s"),
    http_response("not_found_s")
  )
);
```

#### http_sse

Pushes a Server-Sent Event. With `.channel`, the event broadcasts to all clients on that channel. Without it, the event returns to the requesting client. Each call writes the components it is given straight to the connection, so consecutive calls build one record: `.event` on one, `.data` on the next. See [HTTP Pipelines](#http-pipelines).

**`.channel` *(by order)***: channel to broadcast on; supports `{{interpolation}}`.
```c
http_sse(.channel = "todos", .event = "new_todo", .data = strings("{{todo}}"))
```

**`.event`**: SSE `event:` line value.
```c
http_sse(.event = "ping")
```

**`.data`**: array of strings, one per SSE `data:` line (multi-line data). Each supports `{{interpolation}}`; a value containing line breaks continues on further `data:` lines, which the client joins back together. A line break in an interpolated `.event` or `.comment` value raises `err_internal`.
```c
http_sse(.event = "msg", .data = strings("line one", "line two"))
```

**`.comment`**: SSE `:` comment line value, useful for keep-alives.
```c
http_sse(.comment = "keep-alive")
```

Combined:
```c
http_sse(.channel = "todos",
  .event = "todo_updated",
  .data = strings("id: {{todo_id}}", "title: {{title}}"),
  .comment = "broadcast at {{timestamp}}"
)
```

#### html and json

Renders a template asset into the pipeline context: `html()` renders HTML, and `json()` JSON, both with Mustache. An `html()` template may be a Markdown asset: it is rendered with Mustache, then converted to HTML as GitHub-flavored Markdown (CommonMark plus tables, strikethrough, autolinks, and task lists).

**`.template_key` *(by order)***: asset to render; `html()` reads `<key>.html` or `<key>.md`, and `json()` `<key>.json`.
```c
html(.template_key = "todos", .context_key = "todos_s")
```

**`.context_key` *(by order)***: context key to write the rendered output to.
```c
html(.template_key = "todos", .context_key = "todos_s")
```

Markdown, as a partial of an HTML page, so the page keeps its HTML layout while the content is written in Markdown:
```html
<!-- welcome_page.html; welcome.md: # Welcome, {{user_name}} -->
{{< layout}}
  {{$body}}<article>{{> welcome}}</article>{{/body}}
{{/layout}}
```
```c
html("welcome_page", "welcome_s")
```
A Markdown asset rendered on its own, `html("welcome", "welcome_h")`, gives its HTML fragment, for a feed or an email.

JSON, for an API client:
```json
// todos.json
[
  {{#todos_data}}
  {"id": {{id}}, "title": {{title}}, "url": {{url:todos:todo}}},
  {{/todos_data}}
]
```
```c
sql_query({"todos_db", "get_todos", "todos_data"}),
json("todos", "todos_j"),
http_response("todos_j", .mime = mime_json)
```
In a `.json` template, a tag where a JSON value goes writes one: a value that arrived as a number or boolean (SQLite `INTEGER`/`REAL` columns, JSON numbers and booleans from `fetch()` or a `.key.json`) is written bare, and everything else, including values set with `context_set_string()`, as a quoted string, so a tag never needs quotes around it. A tag inside a quoted string is escaped as string contents: `"greeting": "Hello, {{name}}"`. `{{{name}}}` inserts a value as written, such as JSON another `json()` rendered. The template is JSONC, so comments and trailing commas are allowed, and a section can end each item with a comma; `json()` writes what it rendered as strict JSON, and output that is not JSON fails the render.

The template decides the shape. An endpoint about one item writes an object, and `null` when there is none; pair it with `.error_on_empty` on the query to answer a missing item with 404 instead:
```json
// todo.json
{{#todo_d}}{"id": {{id}}, "title": {{title}}}{{/todo_d}}{{^todo_d}}null{{/todo_d}}
```

#### html_template, markdown_template, and json_template

Declare an HTML, Markdown, or JSON template asset in code. All three are declared at module level, like `http()`. `html_template("todo_row", ...)` registers the asset that `todo_row.html` would, `markdown_template()` the one a `.md` file would, and `json_template()` the one a `.json` file would, as if the file sat beside the module's `.c` file, so `html()`/`json()`, partials, overrides, and the boot check treat it as that file. A declaration and a file with the same key and type in the same folder fail the boot, and so do an HTML and a Markdown asset with the same key.

**`.template_key` *(by order)***: asset key.
```c
html_template(.template_key = "todo_row",
  .template = "<li>{{title}}</li>"
);
```

**`.template` *(by order)***: template source. It is code: pass a string literal, never a context value.
```c
html_template("todo_row",
  "<li>{{title}}</li>"
);
markdown_template("welcome",
  "# Welcome, {{user_name}}"
);
```

#### http_response

Sends a pipeline context value as the HTTP response.

**`.context_key` *(by order)***: key of the rendered content to send.
```c
http_response(.context_key = "todos_s")
```

**`.status`**: HTTP response status (default `http_ok`). Values: `http_ok` (200), `http_created` (201), `http_redirected` (302), `http_bad_request` (400), `http_unauthorized` (401), `http_forbidden` (403), `http_not_found` (404), `http_internal` (500).
```c
http_response(.context_key = "not_found_s", .status = http_not_found)
```

**`.mime`**: the response content type. Values: `mime_html`, `mime_text`, `mime_event_stream`, `mime_json`, `mime_javascript` (default `mime_html`).
```c
http_response(.context_key = "plain_s", .mime = mime_text)
```

Combined:
```c
html("not_found", "not_found_s"),
http_response(.context_key = "not_found_s", .status = http_not_found)
```

#### http_file_response

Sends a stored file as the HTTP response. **`.table_key` *(by order)*** names a one-row table with the columns an upload has: `data` (a blob, or a string) is the body, `type` the content type, and `name` the filename, so no `.mime` is needed. The response carries `X-Content-Type-Options: nosniff` and a `Content-Disposition` naming `name`: `inline` for images (except SVG), `attachment` for everything else, so an uploaded HTML or SVG file downloads instead of running as your site. Who may fetch the file is up to the resource's own steps, such as the `pre()` gate here:
```c
http("avatar", "/users/:id/avatar",
  pre(cookie_logged_in(), validate({"input:id", positive_integer_valid})),
  get(
    sql_query({"app_db", "get_avatar", "avatar_d", .error_on_empty = true}), // select name, type, data ...
    http_file_response("avatar_d")
  )
);
```
A table straight from an upload works too, so a file can be echoed back without storing it.

#### http_headers and http_cookies

Set HTTP response headers and cookies declaratively; values support `{{interpolation}}`. An interpolated value containing a carriage return, line feed, or NUL raises `err_internal`, so request data cannot add headers.

**`.key` / `.value` *(by order)***: name and value of a header, or of a cookie and its attributes.

`http_headers()` sets one response header per pair:
```c
http_headers({"X-Request-Id", "{{request_id}}"}, {"Cache-Control", "no-store"})
```

`http_cookies()` takes the cookie as the first pair and its attributes as the rest:
```c
http_cookies({"session", "{{sid}}"}, {"HttpOnly"}, {"Secure"}, {"SameSite", "Lax"}, {"Max-Age", "3600"})
```

Every cookie is signed with the key in `secret:cookie_secret`, usually the file `/run/secrets/cookie_secret`. `http.h` reads it like any secret, so a production build refuses to start without it (see [Configuration](#configuration)); in dev mode, when it is unset, `http` sets a random one at startup, so dev sessions end on restart. Generate one with `openssl rand -hex 32` and keep it stable, or every session ends. On later requests, a cookie whose signature checks out is put in context as `cookie:<name>` (`{{cookie:session}}`); `validate()` copies one to its unprefixed name when a pipeline wants it there. Unsigned and tampered cookies are dropped, so a client can neither change a cookie's value nor add a cookie of its own.

#### http_redirect, http_redirect_external, and http_reroute

`http_redirect()` returns a 302 to the client, causing the browser to navigate. `http_reroute()` re-enters the router server-side and runs the target resource's `pre()` and GET pipeline within the same request. The whole context carries over, and the response keeps the status of the error being handled, so a form re-rendered after a failed `validate()` returns 400. A resource's `pre()` runs at most once per request: rerouting to the resource that is already handling the request goes straight to its GET. A request that reroutes more than 8 times (a loop) fails with `err_internal`. `:params` in the target's URL pattern are read from the current context by matching key names.

**`http_redirect(module, resource)`**: returns a 302 to a resource, naming its module as templates do (`{{url:module:resource}}`), so it reads the same for the module's own resources and another module's: the browser makes the request, so it can cross modules. `.module_key` *(by order)* names the module (`app` for `app.c`), `.resource_key` *(by order)* the resource; required `:params` are read from context by name.
```c
http_redirect("app", "todos") // 302 to /todos
http_redirect("app", "todo") // 302 to /todos/{{id}}, id read from context
http_redirect("app", "org_todo") // 302 to /orgs/{{org}}/todos/{{id}}, org and id read from context
http_redirect("activity", "activity") // 302 to the activity module's /activity
http_redirect("cookie_auth", "account") // 302 to the built-in account page
```

**`http_reroute(resource)`**: runs a resource of its own module in-process. It takes only the resource's name, since a reroute runs the target's pipelines inside the current request and so never crosses modules.
```c
http_reroute("todo") // run the todo GET pipeline in-process, id read from context
```

**`http_redirect_external(url)`**: returns a 302 to a URL outside the app, such as an identity provider's sign-in page. It is the only step that sends a visitor off-site; `http_redirect()` takes only resources. `.url` *(by order)* is interpolated: values after the `?` are percent-encoded, so they cannot add parameters; values before it are inserted as written, so keep request data out of the scheme, host, and path, or the step becomes an open redirect.
```c
http_redirect_external("{{env:idp_url}}/authorize?client_id={{env:idp_client_id}}&state={{state}}")
```

#### http_url

Writes the full URL of a resource, scheme and host included, to a context key, for a pipeline that needs one of the app's URLs as a value: a link in an email body, the `redirect_uri` an identity provider sends the visitor back to, or a callback URL sent to another service. Pages link with [`{{url:}}`](#templates) instead, and a pipeline sends the visitor to a page with `http_redirect()`. The scheme and host come from `APP_URL` (see the settings above), never from the request, so a client cannot change them, and the step works the same in a task, a cron run, or a subscriber, where there is no request.

**`.module_key`** / **`.resource_key`** *(by order)*: the resource, naming its module as `http_redirect()` does; required `:params` are read from context by name.

**`.context_key`** *(by order)*: context key for the URL.
```c
http_url("todos", "todo", "todo_url") // https://myapp.example/todos/{{id}}, id read from context
```

### nomadnet

Activate with `#include <nomadnet.h>`. It provides the resource/pipeline model for [Reticulum](https://reticulum.network/) destinations: `nomadnet()` declares a resource the same way `http()` does, with the same verb pipelines, `pre()`, and `error()`/`repair()` handlers. There is no `sse()`: delivery is message-based.

Pages are written in Micron, Reticulum's markup, rendered by `micron()`.

**Resource key** *(first)*: resource name, unique among the module's `nomadnet()` resources, used by `{{url:module:resource}}` and `nomadnet_reroute()`.
```c
nomadnet("todos", "/todos", get( ... ));
```

**URL** *(second)*: destination path. Supports `:params`.
```c
nomadnet("todo", "/todos/:id", get( ... ));
```

**`pre(...)`**: shared steps that run before every verb pipeline on the resource.
```c
nomadnet("todo", "/todos/:id",
  pre(nomadnet_logged_in(), nomadnet_session(), validate({"input:id", positive_integer_valid, "must be a number"})),
  get( ... )
);
```

**`get(...)` `post(...)` `put(...)` `patch(...)` `delete(...)`**: verb pipelines, identical in shape to their `http()` counterparts.

**`error(code, ...)` / `repair(code, ...)`**: resource-scoped error and repair pipelines. See [Error and Repair Pipelines](#error-and-repair-pipelines).

**Request data.** Each request puts these keys in context:

* `input:<field>`: each Micron link field (`|title`, `|finished=1`) and each URL `:param`, the counterparts of HTTP's form fields.
* `server:method`, `server:path`, `server:url`: the request method (from `{{method:verb}}`, else GET), path, and full URL.

Reticulum has no headers, cookies, or IP addresses, so there is no `client:` or `cookie:` scope and no `server:client_ip`.

The peer's identity reaches the app only through [nomadnet_auth](#nomadnet_auth): `nomadnet_logged_in()` gates a resource and `nomadnet_session()` loads `user`, for the same users as [cookie_auth](#cookie_auth).

**`micron(template_key, context_key)`**: renders a Micron template asset into context, the way `html()` renders Mustache. Micron assets are ordinary files (`micron("todos", ...)` reads `todos.mu`), so Mustache interpolation and sections work inside them; `{{x}}` escapes Micron markup, so a value cannot inject formatting or links.

**`micron_template(template_key, template)`**: declares a Micron template asset in code, at module level, like `nomadnet()`: `micron_template("todo_row", ...)` registers the asset that `todo_row.mu` would, as if the file sat beside the module's `.c` file. See [text_template](#text_template).
```c
micron_template("todo_row",
  "`[{{title}}`{{url:todos:todo}}]"
);
```

**`nomadnet_response(context_key)`**: sends a context value back to the requesting peer.

**`{{url:module:resource}}`** and **`{{method:verb}}`**: resolve `nomadnet()` resources too. `{{url:module:resource}}` gives the destination path. Micron links carry no request method, so every non-GET verb, `post` included, is selected with `{{method:verb}}`, which `micron()` renders as a `_method=<verb>` link field, `|`-separated from any others:
```
`[add`{{url:todos:todos}}`{{method:post}}|title]
`[done`{{url:todos:todo}}`{{method:patch}}|finished=1]
```

**`nomadnet_reroute(name)`**: re-enters the router in-process and runs the target resource's `pre()` and GET pipeline, like `http_reroute()`, and likewise only within its own module. `:params` are read from context by matching key names.

Combined:
```c
#include <nerack.h>
#include <nomadnet.h>
#include <nomadnet_auth.h>
#include <sqlite.h>

module(){
  nomadnet("todos", "/todos",
    pre(nomadnet_logged_in(), nomadnet_session()),
    get(
      sql_query({"todos_db", "get_todos", "todos_data", .error_on_empty = true}),
      micron("todos", "todos_s"),
      nomadnet_response("todos_s")
    ),
    post(
      validate({"input:title", not_empty_valid, "cannot be empty"}),
      sql_query({"todos_db", "create_todo"}),
      nomadnet_reroute("todos")
    ),
    error(err_not_found, micron("no_todos", "no_todos_s"), nomadnet_response("no_todos_s"))
  );
}
```

The same module can serve both protocols: declare `http(...)` and `nomadnet(...)` resources side by side, sharing queries, routines, and event subscriptions, and render Mustache for one and Micron for the other. Resource names are per protocol, so a module serving the same path over both can give both resources the same name: `{{url:todos:home}}` reaches the `http()` one from an HTML template and the `nomadnet()` one from a Micron template.

## Bundled Modules

Beyond the [protocols](#protocols), the SQLite [engine](#engines), `pubsub` for [events](#event-pipelines), and `task` for [tasks and cron](#tasks), these modules are bundled. Activate each one by `#include`ing its header.

* [htmx](#htmx)
* [datastar](#datastar)
* [tailwind](#tailwind)
* [daisyui](#daisyui)
* [auth](#auth)
* [cookie_auth](#cookie_auth)
* [nomadnet_auth](#nomadnet_auth)

### htmx

Activate with `#include <htmx.h>`. It serves the htmx runtime as the static file `htmx.min.js` and sets the `is_htmx` context flag on requests carrying the `HX-Request` header, to resources of modules that include `htmx.h`. Pair the flag with `.if_context_key`/`.unless_context_key` to return a fragment to htmx and a full page to a direct visit, or use `hx-boost` to upgrade ordinary links and forms into AJAX swaps.

```c
#include <nerack.h>
#include <http.h>
#include <htmx.h>

module(){
  http("todos", "/todos",
    get(
      sql_query({"todos_db", "get_todos", "todos_data"}),
      html("todos_fragment", "frag_s", .if_context_key = "is_htmx"),
      http_response("frag_s", .if_context_key = "is_htmx"),
      html("todos_page", "page_s", .unless_context_key = "is_htmx"),
      http_response("page_s", .unless_context_key = "is_htmx")
    )
  );
}
```

Link the runtime once in the page `<head>`:
```html
<head><script src='{{public:htmx.min.js}}'></script></head>
<body hx-boost='true'>...</body>
```

### datastar

Activate with `#include <datastar.h>`. It serves the Datastar runtime as the static file `datastar.js` and provides `datastar()` for pushing reactive fragment and signal patches over an SSE channel. A page opens an SSE connection (a resource's `sse()` channel); pipelines push patches to that channel, and Datastar applies them in the DOM.

`datastar()` patches a context value into the page by target (element id or CSS selector). The first value is the channel (supports `{{interpolation}}`).

**`.channel` *(by order)***: channel to push to. Omit it to patch only the client that sent the current Datastar request: the patch goes back as that request's response, the way `http_sse()` without a channel answers the requester. Use this for feedback meant for one tab, such as a validation error.
```c
html("todo_row", "todo_row_s"),
datastar(.channel = "todos", .target = "#todo-list", .mode = datastar_append, .elements_key = "todo_row_s")
```
```c
error(http_bad_request,
  html("todo_error", "todo_error_s"), // <p id="todo_error">{{error_message:title}}</p>
  datastar(.target = "#todo_error", .elements_key = "todo_error_s")
)
```

**`.target`**: element id or CSS selector for the element to patch; supports `{{interpolation}}`.
```c
.target = "#todo-{{id}}"
```

**`.mode`**: how the rendered fragment is applied to the target (a `datastar_mode`). Default `datastar_outer`.
```c
.mode = datastar_replace
```

**`.elements_key`**: context key holding the rendered HTML fragment to patch in. Not required for `datastar_remove`.
```c
.elements_key = "todo_row_s"
```

**`.signals_key`**: context key holding a JSON object, such as one [`json()`](#html-and-json) rendered, whose fields are merged into the client's signals.
```c
json("ui_state", "ui_state_j"), // ui_state.json: {"count": {{count}}, "editing": false}
datastar(.channel = "todos", .signals_key = "ui_state_j")
```

**`.javascript`**: JavaScript to execute on the client.
```c
.javascript = "window.scrollTo(0, document.body.scrollHeight)"
```

**Patch modes (`datastar_mode`):** `datastar_outer`, `datastar_inner`, `datastar_replace`, `datastar_prepend`, `datastar_append`, `datastar_before`, `datastar_after`, `datastar_remove`.

Example: a POST inserts a row, gets it back with `RETURNING`, and appends it to every connected client's list:

```c
http("todos", "/todos",
  // Each browser opens this channel and listens for patches.
  sse("todos"),

  post(
    validate({"input:title", not_empty_valid}),
    // RETURNING gives the new row back; capture it under "todo".
    sql_query({"todos_db", "insert_todo", "todo", .error_on_empty = true}),
    // Render the new row, then patch it into the list for everyone on the channel.
    html("todo_row", "todo_row_s"),
    datastar(.channel = "todos",
      .target = "#todo-list",
      .mode = datastar_append,
      .elements_key = "todo_row_s"
    )
  )
);
```

Removing an element needs only a selector:
```c
datastar(.channel = "todos", .target = "#todo-{{id}}", .mode = datastar_remove)
```

Datastar sets the `is_datastar` context flag on requests it originates, to resources of modules that include `datastar.h`, usable with `.if_context_key`/`.unless_context_key`. The signals a Datastar request sends (a JSON body, or the `datastar` query parameter on GET) land in `input:` scope, so `validate()` validates them like form fields.

Link the runtime once in the page `<head>`:
```html
<head><script type='module' src='{{public:datastar.js}}'></script></head>
```

### tailwind

Activate with `#include <tailwind.h>`. Each module that includes it gets a stylesheet of its own, compiled from the Tailwind utility classes of the templates it can see (its own template files and inline templates, and the root's, such as a shared `layout.html`, skipping what the asset scan skips), served as that module's static file `tailwind.css`, so `{{public:tailwind.css}}` links the stylesheet of the module rendering the page. A class Tailwind does not know is left out silently, so a template written for daisyUI is unstyled in a module without `daisyui.h`: put the UI modules the whole app uses in [`app.h`](#project-layout), so every module has them. Use Tailwind classes directly in templates; there is no separate build step: dev mode compiles the stylesheet as it starts, and `nerack build` compiles it minified into the binary.

Tailwind is configured in CSS. To set a theme or add a plugin, put the stylesheet's input in `overrides/tailwind/tailwind.css`, beside a `module.c` with an empty `module(){}`, as for any override. `/*! ... */` comments that open the file, such as a license banner, are kept at the top of the stylesheet, minified or not:

```css
/* overrides/tailwind/tailwind.css */
@import "tailwindcss";
@theme { --color-brand: #0f766e; }
```

```html
<head><link rel='stylesheet' href='{{public:tailwind.css}}'></head>
<body class='bg-gray-950 text-white min-h-screen'>
  <h1 class='text-3xl font-bold text-center mb-8'>Vote for which is roundest</h1>
</body>
```

### daisyui

Activate with `#include <daisyui.h>`. It includes [tailwind](#tailwind) and adds daisyUI's components to the same stylesheet, only the ones the templates use, so `{{public:tailwind.css}}` links them too. Use daisyUI and Tailwind classes directly in templates.

```html
<head><link rel='stylesheet' href='{{public:tailwind.css}}'></head>
<body>
  <button class='btn btn-primary'>Click Me</button>
</body>
```

daisyUI's default themes are `light`, and `dark` when the system prefers it. To pick others, set plugin options, or define a theme of your own, put daisyUI's lines in `overrides/daisyui/daisyui.css`, beside a `module.c` with an empty `module(){}`. The paths `./daisyui.mjs` and `./daisyui-theme.mjs` name daisyUI's plugins:

```css
/* overrides/daisyui/daisyui.css */
@plugin "./daisyui.mjs" { themes: light --default, dark --prefersdark, cupcake; }
@plugin "./daisyui-theme.mjs" { name: "brand"; --color-primary: #0f766e; }
```

### auth

The user store behind [cookie_auth](#cookie_auth) and [nomadnet_auth](#nomadnet_auth); each includes it, so apps never include `auth.h` themselves. It owns the users database: each user's id, email (unique), short name, and salted password hash, plus pending link codes. Credentials that belong to one protocol live with that protocol's module, keyed by `user_id`: HTTP sessions in [cookie_auth](#cookie_auth), bound Reticulum identities in [nomadnet_auth](#nomadnet_auth). Apps never query any of these databases: an app knows the current user only through `user_id` and the `user` record (`id`, `email`, `short_name`) that the front-end modules load.

**`auth_user()`**: finds or creates the user for a verified `email` in context, and puts its id in `user_id`. A new user takes `short_name` from context, and has no password, so it can sign in only through the credential that created it (or one linked later). It trusts `email` completely: use it only after an external check, such as an identity provider's verified response, never on a form value. Pair it with `cookie_sign_in()` or `nomadnet_sign_in()`, typically in an [override of cookie_auth](#signing-in-through-sso) that signs users in through an organization's SSO.
```c
auth_user(),
cookie_sign_in()
```

**Events.** `auth` publishes these, each carrying `user_id`; the front ends subscribe to them, and so can apps (`#include <pubsub.h>`):
* `user_created`: a user signed up or was created by `auth_user()`.
* `user_credentials_changed`: the user's password changed. `cookie_auth` deletes the user's old sessions (they already stopped working; see Sessions under [cookie_auth](#cookie_auth)).
* `user_deleted`: the user is gone. `cookie_auth` deletes their sessions and `nomadnet_auth` unbinds their identities; an app deletes the data it keyed by `user_id`.
```c
subscribe("user_deleted",
  accepts("user_id"),
  sql_query({"todos_db", "delete_user_todos"}) // delete from todos where user_id = {{user_id}}
);
```
Delivery is durable but asynchronous: subscribers run shortly after the change, never inside the request that made it. Anything that must take effect immediately, such as revoking sessions, does not wait on an event.

Because both front ends share it, a user is one user on every protocol: sign up over HTTP, link a Reticulum identity, and `user_id` is the same in `http()` and `nomadnet()` pipelines, so app data keyed by `user_id` follows the user across protocols.

**Database.** `auth` keeps its users in a SQLite database under the key `auth_db`. To move them, for example to a Postgres database shared by several Nerack processes, override the module and declare `auth_db` with another SQL engine (see [Modules and Composition](#modules-and-composition)). The override's migrations, in its folder, create the same tables as the bundled ones, in that engine's dialect. `cookie_auth`'s sessions (`cookie_auth_db`) and `nomadnet_auth`'s identities (`nomadnet_auth_db`) move the same way.
```
└── overrides/
    └── auth/
        ├── module.c # module(){ postgres("auth_db", ...); }
        └── create_users_table.sql
```
```c
// overrides/auth/module.c
#include <nerack.h>
#include <postgres.h>

module(){
  postgres("auth_db", "{{secret:auth_database_url}}", {"create_users_table", "create_link_codes_table"});
}
```

### cookie_auth

Activate with `#include <cookie_auth.h>`. It provides cookie-based authentication for HTTP as pipeline steps, over the users in [auth](#auth). The module is self-contained: including the header mounts the `/login`, `/logout`, `/signup`, and `/account` resources and ships their pages, so `{{url:cookie_auth:login}}`, `{{url:cookie_auth:logout}}`, and `{{url:cookie_auth:account}}` resolve with no app code. `cookie_logged_in()` and `cookie_session()` are ordinary steps, independent of each other; place them in `pre()` or a verb pipeline, alone or together, as the resource needs.

Its settings (see [Configuration](#configuration)):

| Variable | Default | Purpose |
|---|---|---|
| `SESSION_DAYS` | `30` | Days a session lasts without use. |
| `SESSION_MAX_DAYS` | `90` | Days a session lasts however active. |

Users live in [auth](#auth), which apps never query: an app knows the current user only through `user_id` and the `user` record. Signup takes an email (unique; a duplicate re-renders the form with an error), a password, and a short name, each checked with [validate](#validate). Passwords are stored only as salted hashes.

Ownership is the app's job. Scope each query to the current user and let `.error_on_empty` turn another user's row into a 404:
```sql
-- delete_todo.sql
delete from todos where id = {{id}} and user_id = {{user_id}}
```
```c
sql_query({"todos_db", "delete_todo", .error_on_empty = true})
```

**Sessions.** Signing in creates a session, stored in the module's own database, and sets a signed, `HttpOnly` session cookie holding its random id; the cookie never carries the user id itself. A session expires after `env:session_days` (default 30) without use, renewed as it is used (at most once a day), and after `env:session_max_days` (default 90) however active, which forces a fresh login. Each device signs in to its own session. Logging out deletes that session on the server, so a copied cookie stops working too. A password change ends every other session at once: each session check also rejects a session started before the user's last credential change, and the request that changed the password gets a fresh session. Deleting the user ends all their sessions.

**`cookie_logged_in()`**: checks for a live session. If there is none (no cookie, or an expired or deleted session), redirects to the login page, which authenticates the visitor, starts a session, and redirects back. When there is one, it puts the session's `user_id` in context, so later steps can interpolate `{{user_id}}` in SQL and connection strings. It does not load the user record; add `cookie_session()` when the pipeline also needs `user`.
```c
http("todos", "/todos", pre(cookie_logged_in(), cookie_session()), get( ... ));
```

**`cookie_session()`**: when there is a live session, puts its `user_id` in context and loads that user's record as `user`, with `id`, `email`, and `short_name` (never the password hash). Use it wherever pipelines or templates read the current user. On a public page such as an about or landing page, use it alone with no gate: the header can then show the user when signed in, a sign-in link otherwise.
```c
http("about", "/about", pre(cookie_session()), get( ... ));
```
```html
{{#user}}Signed in as {{short_name}} · <form method='post' action='{{url:cookie_auth:logout}}'><button>log out</button></form>{{/user}}
{{^user}}<a href='{{url:cookie_auth:login}}'>sign in</a>{{/user}}
```

**`cookie_link()`**: issues a one-time link code for the signed-in user into `link_code`. A code works once and expires after 10 minutes. The built-in `/account` page uses it so a user can link a Reticulum identity: entering the code on the [nomadnet_auth](#nomadnet_auth) link page, while identified, binds that identity to this user. The code proves the user holds both the HTTP session and the identity key; an identity hash typed into a form would not.

**`cookie_sign_in()`**: signs in the user whose id is in `user_id`: starts a session, sets its cookie, and returns the visitor to the page that sent them to sign in (or `/` when there is none), as a successful `cookie_login()` does after its password check. Use it after `auth_user()` when a user is verified some other way; it ends the pipeline, so no redirect step follows it.

**`cookie_login()` / `cookie_logout()` / `cookie_signup()` / `cookie_link()`**: the actions behind the module's built-in resources. Change them by overriding the module (see [Modules and Composition](#modules-and-composition)): `overrides/cookie_auth/module.c`. To change only how a built-in page looks, add `login.html`, `signup.html`, or `account.html` to that folder. To change a resource's URL or steps, declare it there under the same name (`login`, `logout`, `signup`, `account`), calling the matching action. A replacement that leaves out the action no longer does that job; `cookie_logged_in()` still redirects to whatever `login` is.
```c
// overrides/cookie_auth/module.c
module(){
  http("login", "/login",
    get(
      html("login", "login_s"),
      http_response("login_s")
    ),
    post(cookie_login())
  );
  http("logout", "/logout", post(cookie_logout()));
  http("signup", "/signup",
    get(
      html("signup", "signup_s"),
      http_response("signup_s")
    ),
    post(cookie_signup())
  );
  http("account", "/account",
    pre(cookie_logged_in(), cookie_session()),
    get(html("account", "account_s"), http_response("account_s")),
    post(cookie_link(), html("account", "account_s"), http_response("account_s"))
  );
}
```

Combined: gate the resources that need auth, then read user fields in that module's templates.
```c
// modules/todos/module.c
#include <nerack.h>
#include <http.h>
#include <cookie_auth.h>

module(){
  http("todos", "/todos",
    pre(cookie_logged_in(), cookie_session()),
    get(
      html("todos", "todos_s"),
      http_response("todos_s")
    )
  );
}
```
```html
<!-- once cookie_session() has loaded the user, templates can read it -->
{{#user}}
  <span>Hi, {{short_name}}</span>
{{/user}}

<!-- logout changes state, so it is a POST form, not a link -->
<form method='post' action='{{url:cookie_auth:logout}}'><button>Log out</button></form>
```

#### Signing in through SSO

To sign users in through an organization's identity provider, keep [auth](#auth)'s users and cookie_auth's sessions and change only how users sign in: [override](#modules-and-composition) cookie_auth's `login`, and add a module for the provider's callback.

```
├── modules/
│   └── sso/
│       └── module.c # the identity provider's callback
└── overrides/
    └── cookie_auth/
        └── module.c # login sends the visitor to the identity provider
```

```c
// overrides/cookie_auth/module.c
#include <nerack.h>
#include <http.h>

module(){
  // cookie_logged_in() redirects to login, which now sends the visitor to the identity provider
  http("login", "/login",
    get(
      run(^(){ new_sso_state(); }), // sets state to a random token
      http_cookies({"sso_state", "{{state}}"}, {"HttpOnly"}, {"Max-Age", "600"}),
      http_url("sso", "callback", "callback_url"), // https://myapp.example/sso/callback
      http_redirect_external("{{env:idp_url}}/authorize?client_id={{env:idp_client_id}}"
        "&redirect_uri={{callback_url}}&state={{state}}")
    )
  );
}
```

```c
// modules/sso/module.c
#include <nerack.h>
#include <http.h>
#include <cookie_auth.h>

module(){
  http("callback", "/sso/callback",
    get(
      validate({"input:code", token_valid}, {"input:state", token_valid}),
      json("token_request", "token_request_j"), // token_request.json: {"code": {{code}}}
      fetch({fetch_post, "{{env:idp_url}}/token", "idp_user", .body_key = "token_request_j", .mime = mime_json}),
      run(^(){ read_verified_claims(); }), // checks state against cookie:sso_state, sets email and short_name from the verified response
      auth_user(),                       // find or create the user, set user_id
      cookie_sign_in()                   // set the session cookie, return to the page that needed sign-in
    )
  );
}
```
`cookie_session()`, `{{url:cookie_auth:logout}}`, the `/account` page, Reticulum identity linking, and app data keyed by `user_id` keep working unchanged.

### nomadnet_auth

Activate with `#include <nomadnet_auth.h>`. It provides authentication for [nomadnet](#nomadnet) over the same users as [cookie_auth](#cookie_auth), stored in [auth](#auth); the identities bound to them live in this module's own database. A Reticulum identity is a credential bound to a user, like a passkey: the peer proves it holds the identity by identifying over its link, and the identity must be bound to a registered user before it signs anyone in. Including the header mounts the `login`, `signup`, and `link` resources (at `/login`, `/signup`, `/link`; `{{url:nomadnet_auth:login}}` and so on) and ships their Micron pages.

An identified peer binds its identity in one of three ways:
* **Sign up** over NomadNet (email, password, short name): creates the user and binds the identity.
* **Log in** over NomadNet with email and password: binds the identity to an existing user, such as one who signed up over HTTP.
* **Link** with a code from the HTTP `/account` page ([`cookie_link()`](#cookie_auth)): binds without sending a password over NomadNet.

An identity binds to one user; a user can bind several identities. There is no logout: identification is per link, so a peer signs out by not identifying.

**`nomadnet_logged_in()`**: passes when the peer has identified and its identity is bound to a user, and puts `user_id` in context. Otherwise it responds with the built-in login page in place of the rest of the pipeline: an anonymous peer is asked to identify and retry; an identified but unbound peer can log in, sign up, or enter a link code, then returns to the page it asked for. It does not load the user record; add `nomadnet_session()` when the pipeline also needs `user`.
```c
nomadnet("todos", "/todos", pre(nomadnet_logged_in(), nomadnet_session()), get( ... ));
```

**`nomadnet_session()`**: when the peer's identity is bound, puts its `user_id` in context and loads `user` (`id`, `email`, `short_name`, the same record as `cookie_session()`). It never fails: an anonymous or unbound peer has no `user`. Use it alone on public pages.
```c
nomadnet("home", "/", get(nomadnet_session(), micron("home", "home_s"), nomadnet_response("home_s")));
```
```
{{#user}}welcome, {{short_name}}{{/user}}{{^user}}`[sign in`{{url:nomadnet_auth:login}}]{{/user}}
```

**`nomadnet_sign_in()`**: binds the identified peer's identity to the user in `user_id`, so this and later requests from that identity are signed in, then returns the peer to the page it asked for (or `/` when there is none), as `nomadnet_login()` does. Use it after `auth_user()` when a user is verified some other way; the peer must have identified. It ends the pipeline, so no reroute step follows it.

**`nomadnet_login()` / `nomadnet_signup()` / `nomadnet_link()`**: the actions behind the module's built-in resources. Override them the same way as `cookie_auth`'s, in `overrides/nomadnet_auth/module.c`: add `login.mu`, `signup.mu`, or `link.mu` to restyle a page, or declare `login`, `signup`, or `link` to change a resource, calling the matching action.
```c
// overrides/nomadnet_auth/module.c
module(){
  nomadnet("login", "/login",
    get(micron("login", "login_s"), nomadnet_response("login_s")),
    post(nomadnet_login())
  );
  nomadnet("signup", "/signup",
    get(micron("signup", "signup_s"), nomadnet_response("signup_s")),
    post(nomadnet_signup())
  );
  nomadnet("link", "/link",
    get(micron("link", "link_s"), nomadnet_response("link_s")),
    post(nomadnet_link())
  );
}
```

## Static Files

Files in `public/` are served directly. Reference them in templates with `{{public:filename}}` (a path below `public/`, such as `{{public:img/logo.svg}}`), which resolves to a content-checksummed, cache-busted URL with immutable cache headers. Updates invalidate caches automatically; unchanged files cache forever. In dev they are read from disk and reload on change; a production build embeds them in the binary, so `public/` is fixed at build time and nothing is written to it at runtime (store uploads in a database). `.nerackignore` applies inside `public/` as everywhere else.

A module folder may have a `public/` of its own (`modules/<name>/public/`), and bundled modules ship theirs (htmx's `htmx.min.js`, Datastar's `datastar.js`, each Tailwind stylesheet as its module's `tailwind.css`). `{{public:}}` looks a file up the way assets are looked up: the rendering module's own `public/`, then the root's, then those of the bundled and vendor modules it includes. So a shared root layout's `{{public:tailwind.css}}` links each module's own stylesheet, and `overrides/<name>/public/` replaces a bundled or vendor module's file of the same path.

```
public/
├── favicon.png
├── styles.css
└── logo.svg
```

```html
<link rel='icon' href='{{public:favicon.png}}'>
<link rel='stylesheet' href='{{public:styles.css}}'>
<img src='{{public:logo.svg}}' alt='Logo'>
```

This differs from assets like SQL and HTML templates, which are embedded from the root and the module folders and read by steps by key (see [Assets](#assets)). `public/` holds files served to the browser as they are.

## Inspecting an App

`nerack info` compiles the app as dev mode does, checks every name it references, prints what it declares, and exits. It serves nothing and runs no task, schedule, or event, and it needs no setup, so it runs in a fresh clone or in CI. It never opens the app's databases: for schemas and the columns each query returns, it reads their info copies, as dev mode does (see [Modules and Composition](#modules-and-composition)), making or migrating each one first. A broken name fails it with the same message dev mode prints.

```bash
nerack info
```

On its own, it prints the app's surface: what crosses modules, and the modules themselves, never what a module keeps to itself.

* **Resources**: every resource on every protocol, grouped by protocol and sorted by URL, with the methods that have their own steps (`ALL` for a resource with only `pre()`) and the module that declares it.
* **Events**: every event, with the module that publishes it, the keys it gives, and the modules that subscribe.
* **Modules**: every module, with where it comes from: `app.c`, its folder, `vendor/`, or `bundled`, plus its `overrides/` folder when the app overrides it.

The MODULE column names an app module by its folder (`app` for `app.c`) and tags the rest: `(bundled)`, `(vendor)`, and `(override)` for an entry an override declared. Modules are listed `app` first, then app modules, vendor modules, and bundled modules, alphabetically. For an app with two protocols, an overridden `cookie_auth`, and Postgres for users:

```
nerack info · todo_app

Resources
+----------+------------+----------+--------------+-------------------------+
| PROTOCOL | URL        | NAME     | METHODS      | MODULE                  |
+----------+------------+----------+--------------+-------------------------+
| http     | /          | home     | GET          | app                     |
|          | /account   | account  | GET POST     | cookie_auth (bundled)   |
|          | /activity  | activity | GET          | activity                |
|          | /login     | login    | GET POST     | cookie_auth (override)  |
|          | /logout    | logout   | POST         | cookie_auth (bundled)   |
|          | /signup    | signup   | GET POST     | cookie_auth (bundled)   |
|          | /todos     | todos    | GET POST     | todos                   |
|          | /todos/:id | todo     | PATCH DELETE | todos                   |
+----------+------------+----------+--------------+-------------------------+
| nomadnet | /          | home     | GET          | app                     |
|          | /login     | login    | GET POST     | nomadnet_auth (bundled) |
|          | /todos     | todos    | GET POST     | todos                   |
+----------+------------+----------+--------------+-------------------------+

Events
+---------------+-----------+----------------+---------------------+
| EVENT         | PUBLISHER | GIVES          | SUBSCRIBERS         |
+---------------+-----------+----------------+---------------------+
| todo_created  | todos     | user_id, title | activity, reminders |
| todo_finished | todos     | user_id, title | activity            |
+---------------+-----------+----------------+---------------------+

Modules
+---------------+---------------------------------+
| MODULE        | SOURCE                          |
+---------------+---------------------------------+
| app           | app.c                           |
| activity      | modules/activity/               |
| reminders     | modules/reminders/              |
| todos         | modules/todos/                  |
+---------------+---------------------------------+
| mailer        | vendor/mailer/                  |
| postgres      | vendor/postgres/                |
| auth          | bundled, overrides/auth/        |
| cookie_auth   | bundled, overrides/cookie_auth/ |
| http          | bundled                         |
| nomadnet      | bundled                         |
| nomadnet_auth | bundled                         |
| pubsub        | bundled                         |
| sql           | bundled                         |
| sqlite        | bundled                         |
| task          | bundled                         |
+---------------+---------------------------------+

11 resources · 2 events · 15 modules

More: nerack info module <module>
      nerack info resources|events|tasks|routines|dbs|overrides [module]
```

Above the commands, the footer adds a line for each module that needs a look, such as `1 replaced step in reminders: nerack info module reminders` or a database whose info copy could not be opened. On a terminal the tables are coloured (set `NO_COLOR` to turn it off); piped, they print the same without colour.

`nerack info module <module>` summarises one module: its resources, the events it publishes (with the keys they give) and subscribes to (with the keys it accepts), its tasks and cron schedules, its routines, its databases with their engines and table counts, what the app's override changes in it, and its replaced steps (steps that never run because an earlier writer always sets their key; see [Modules and Composition](#modules-and-composition)). Dev mode warns about each replaced step and `nerack build` fails on them.

The detail commands each cover every module, bundled ones included, or only the module named:

| Command | Shows |
|---|---|
| `nerack info resources [module]` | each resource's pipeline for every method, step by step, then the error and repair pipelines that cover it |
| `nerack info events [module]` | each event's publisher and keys, and each subscriber's accepted keys and pipeline |
| `nerack info tasks [module]` | each task and cron schedule (the schedule in words and its next run), with its accepted keys and pipeline |
| `nerack info routines [module]` | each routine's pipeline and where it runs |
| `nerack info dbs [module]` | each database's engine, its connection rendered with every secret masked (`secret:` values, a URL's password, a `password=` parameter, shown as `****`) and `xxxx` for request-only names, its info copy, migrations, and seeds; its tables with their columns and types; and the columns each of its queries returns, which are the names a section over that query's key can read |
| `nerack info overrides [module]` | everything the app's `overrides/` folders change: each resource, database, cron schedule, task, routine, handler, event, and asset, whether it replaced the module's own or was added, and the file that does it |

A pipeline prints as a table, a row per step: the step, what it uses (an asset, database, routine, task, event, resource, or a key it names), the keys it sets, and a note: `pre` for a resource's `pre()` steps, `if <key>`/`unless <key>` for a conditional step, `replaced by <writer>` for a step that never runs, `override` for a step an override supplied.

```bash
nerack info resources todos
```

```
nerack info resources todos · todo_app

http /todos · todos · todos

GET
+---+------------------+-------------------------+------------+------+
| # | STEP             | USES                    | SETS       | NOTE |
+---+------------------+-------------------------+------------+------+
| 1 | cookie_logged_in |                         | user_id    | all  |
| 2 | sql_query        | todos_db, get_todos.sql | todos_data |      |
| 3 | html             | todos.html              | todos_s    |      |
| 4 | http_response    | todos_s                 |            |      |
+---+------------------+-------------------------+------------+------+

POST
+---+------------------+---------------------------+---------+------+
| # | STEP             | USES                      | SETS    | NOTE |
+---+------------------+---------------------------+---------+------+
| 1 | cookie_logged_in |                           | user_id | all  |
| 2 | validate         | input:title               | title   |      |
| 3 | sql_query        | todos_db, create_todo.sql |         |      |
| 4 | emit             | todo_created              |         |      |
| 5 | http_redirect    | todos                     |         |      |
+---+------------------+---------------------------+---------+------+

error http_bad_request
+---+--------------+-------+------+------+
| # | STEP         | USES  | SETS | NOTE |
+---+--------------+-------+------+------+
| 1 | http_reroute | todos |      |      |
+---+--------------+-------+------+------+
```

A query whose SQL has sections cannot be described before it runs, so its columns read `(pending)`; a query that returns no rows has none.

```bash
nerack info dbs todos
```

```
nerack info dbs todos · todo_app

todos_db · todos · sqlite · modules/todos/module.c
connection  file:todo.db?mode=rwc
info copy   data/todo_info.db
migrations  create_todos_table (1 of 1 applied)

+-------+----------+---------+
| TABLE | COLUMN   | TYPE    |
+-------+----------+---------+
| todos | id       | INTEGER |
|       | user_id  | INTEGER |
|       | title    | TEXT    |
|       | finished | INTEGER |
+-------+----------+---------+

+-------------+---------------------+
| QUERY       | COLUMNS             |
+-------------+---------------------+
| create_todo |                     |
| delete_todo |                     |
| get_todos   | id, title, finished |
| update_todo |                     |
+-------------+---------------------+
```

`--json`, with any form, prints the same as one JSON object, with an array per section (empty when the section is), for scripts and coding agents. Each row carries the table's columns as separate fields (methods, keys, subscribers, and a query's columns as arrays, a table's columns as `{name, type}` objects, a pipeline as an array of steps, `next_run` as an RFC 3339 UTC time), plus each entry's declaring `file`.

```bash
nerack info --json
nerack info dbs todos --json
```

## Testing

Test an app from the outside, over its protocols, with any HTTP or browser testing tool. `nerack test` is dev mode for tests: it compiles as strictly as `nerack build`, so a compiler warning fails the start, and every database it opens is a fresh copy beside the real one (migrations and seeds applied, dropped when it stops), so each run starts from the same data, never touches the dev databases, and runs beside other tests. Settings come from `.env` with `.env.test` over it: commit `.env.test` with what the tests share, such as stand-in values for the secrets of steps a scenario replaces. Each test starts its own. It listens on `PORT`, 3000 by default as in dev mode; to run tests beside dev mode, commit `PORT=3001` in `.env.test` (the examples below use it), and give test servers running in parallel each their own `PORT`. State-changing requests from a tool that is not a browser need an `Origin` header matching the app (see CSRF under [HTTP Pipelines](#http-pipelines)).

[Hurl](https://hurl.dev) checks requests and responses:
```hurl
# tests/todos.hurl
POST http://localhost:3001/todos
Origin: http://localhost:3001
[FormParams]
title: milk
HTTP 302

GET http://localhost:3001/todos
HTTP 200
[Asserts]
body contains "milk"
```
```bash
nerack test & pid=$!
hurl --test tests/todos.hurl
kill $pid; wait $pid
```

[Playwright](https://playwright.dev) drives a real browser, for flows such as Datastar or htmx interactions:
```js
// playwright.config.js
import { defineConfig } from '@playwright/test';

export default defineConfig({
  testDir: 'tests',
  use: { baseURL: 'http://localhost:3001' },
  webServer: {
    command: 'nerack test',
    url: 'http://localhost:3001',
  },
});
```
```js
// tests/todos.spec.js
import { test, expect } from '@playwright/test';

test('adding a todo shows it without a reload', async ({ page }) => {
  await page.goto('/todos');
  await page.getByPlaceholder('new todo').fill('milk');
  await page.getByRole('button', { name: 'add' }).click();
  await expect(page.locator('#todos')).toContainText('milk');
});
```
```bash
npx playwright test
```

### Scenarios

A scenario sets up what a test needs without the services or data it would otherwise depend on: `nerack test search_todos` runs the app with the scenario `search_todos`. Each module keeps its own part of a scenario, in a folder of that name in its `tests/`, and the app's part sits in the root's `tests/`; `nerack test` gathers every one, and fails when no folder has that name. A scenario's files are assets that take the place of the module's own of the same name and type for that run; anything else in `tests/`, such as the hurl files or specs that drive it, is the project's own:
```
modules/todos/
├── module.c # seeds("admin_seed", "todos_seed")
├── admin_seed.sql
├── todos_seed.sql
└── tests/
    └── search_todos/
        ├── todos_seed.sql # replaces todos_seed in this scenario
        ├── weather.key.json # the value of weather, instead of its fetch()
        └── search.hurl
```

* **A mock** is a key file (see [Assets](#assets)): `weather.key.json` sets `weather` for the module's pipelines, so the `fetch()` that would set it does not run, nor any other step of the module that sets it. A table key takes a `.key.json` or `.key.csv`, and a string key a `.key.txt`:
  ```json
  [{"day": "Mon", "forecast": "rain"}, {"day": "Tue", "forecast": "sun"}]
  ```
  A mock of a key that a `sql_query()` sets must have that query's columns. A mock of a key a task or subscriber accepts sets it in place of the value its caller or event would pass. Without a mock, the step runs as usual, against the test's databases.
* **A seed** replaces the seed of that name: each database still applies its `seeds()` in order, with the scenario's file in place of the one it names, so the others still apply (above: `admin_seed` as written, then the scenario's `todos_seed`). An empty file leaves a seed out, and `todos_seed.postgres.sql` replaces only the Postgres variant (see [sql_query](#sql_query)).
* **Any other asset**, such as a template, a query, or a partial, is replaced the same way.

A replaced step is still checked like any other, its keys, assets, and `env:` and `secret:` names included, so a typo in a step every test mocks still fails the boot. A run fails, naming the file, when a scenario file replaces nothing (no asset of its name and type in its module, or, for a key file, no step setting its key and no template reading it), or a mock's columns differ from its query's.

### Coverage

Each run records which template and step names it saw resolve, and stopping it writes the record to `.build/test/`. One run covers only part of the app, so after the whole suite, `nerack test --report` merges every run's record and fails if any name that only the running app can check (see [Modules and Composition](#modules-and-composition)) never rendered with a value in any of them, listing each as "rendered, never resolved" or "never rendered"; a step a scenario replaces in every run is no gap. It only merges runs of the same build, and deletes the records once read, so each suite starts its own:
```bash
for scenario in search_todos empty_list; do
  nerack test $scenario & pid=$!
  hurl --test modules/*/tests/$scenario/*.hurl
  kill $pid; wait $pid
done
npx playwright test
nerack test --report
```

## Building and Deploying

`nerack build` compiles the app into `output/app.<arch>` for each architecture in `.nerack/arch` (see [Architectures](#architectures)): one static Linux binary with every module, asset, and `public/` file embedded, needing nothing else on the server. It is strict: any compiler warning fails it, naming the file. It needs no setup, so CI builds in a fresh clone. Beside the binaries, `output/` holds `THIRD_PARTY_LICENSES` and a package for each exported module (see [Exporting](#exporting)). Copy a binary to a server and run it, or let `nerack docker` put it in an image.

### Deploying with Docker

`nerack docker` runs `nerack build`, then builds one image per architecture it built, `myapp:latest-x86_64` (named after the project folder and the architecture), with Docker (Podman works through its `docker` command, from the `podman-docker` package). Each image lands in the local image store, ready to run with `docker compose up`, to tag and push to a registry (`docker tag myapp:latest-x86_64 registry.example.com/myapp:1.4`), or to deploy as a stack. `nerack docker --arch arm64` builds the arm64 image for one run, like `nerack build`. Either machine builds either image.

It builds from three files at the project root. When one is missing, the run writes a starter and says so; from then on the file is the project's to change and commit, and `nerack docker` never rewrites it:

* `Dockerfile`: an Alpine image holding the app, with CA certificates and time zones, `/data` (the app's `data/` folder) as its volume, and a non-root user. `nerack docker` builds it once per architecture, passing the architecture as `ARCH`. The app brings its own libc, so any Linux base works: change the `FROM` lines, or add system packages to the first stage and copy what they install into the second:
```dockerfile
FROM --platform=$BUILDPLATFORM docker.io/library/alpine:3.20 AS files
RUN apk add --no-cache ca-certificates tzdata && mkdir /data

FROM docker.io/library/alpine:3.20
ARG ARCH
COPY --from=files /etc/ssl/certs/ca-certificates.crt /etc/ssl/certs/ca-certificates.crt
COPY --from=files /usr/share/zoneinfo /usr/share/zoneinfo
COPY --from=files --chown=65532:65532 /data /data
COPY output/THIRD_PARTY_LICENSES /THIRD_PARTY_LICENSES
COPY output/app.${ARCH} /app
WORKDIR /
VOLUME /data
EXPOSE 3000
USER 65532:65532
ENTRYPOINT ["/app"]
```
* `.dockerignore`: lets only the `output/app.*` binaries and `output/THIRD_PARTY_LICENSES` into the build, so `.build/`, `.git/`, the databases, and `.env` never reach it. Add a line for each file the `Dockerfile` copies in.
* `compose.yml`: the app's service, its `/data` volume, an optional `.env` for settings, and each [secret](#configuration) the app reads, from the environment variable of its name in capitals wherever Compose runs (an app using `http.h` reads `cookie_secret`, so `COOKIE_SECRET`):
```yaml
name: myapp
services:
  myapp:
    image: myapp:latest-x86_64
    ports: ["3000:3000"]
    env_file:
      - path: .env
        required: false
    secrets: [cookie_secret]
    volumes: ["data:/data"]
secrets:
  cookie_secret:
    environment: COOKIE_SECRET
volumes:
  data:
```
Change it as the app grows: add a Postgres service, add secrets, or drop the volume once nothing uses SQLite. On a server, the platform's secret store provides `cookie_secret`:
```bash
nerack docker
COOKIE_SECRET=$(openssl rand -hex 32) docker compose up
```

### Scaling

One process uses every core of its machine, set by `HTTP_REACTOR_COUNT` and `WORKER_COUNT` (see [Configuration](#configuration)). Beyond one machine, scale by placement: run the same binary on several machines, of different sizes where part of the app needs more hardware, and have the load balancer send each group its routes. An app whose `images` module processes uploads can run on three large machines that receive `/images` and its subpaths, while four small ones take every other route. No module is split out into a service of its own.

Each machine keeps its own SQLite databases, so decide for each database where it lives; a module can declare several, on different engines:

* **Shared data:** data every machine reads, such as the app's records and the users and sessions in `auth_db` and `cookie_auth_db`, goes on a networked engine such as Postgres, declared in the module or moved there by an override (see [Modules and Composition](#modules-and-composition)), so a user signed in on one machine is signed in on all of them.
* **Tasks and events:** `task_db` and `pubsub_db` stay on SQLite by default, so each machine runs the tasks and event deliveries of the requests it received. Cron schedules then fire on every machine; to run each once across them, move `task_db` to the shared engine, and any machine then claims any task or scheduled run from it.
* **Per-tenant databases:** SQLite databases per tenant (`file:{{user_id}}_todo.db`) work when the load balancer keeps each tenant on one machine.

### Cleaning up

Each version unpacks its toolchain and headers into `~/.cache/nerack/<version>/` on first run. Nothing is removed on its own. `nerack remove <version>...` removes installed versions and their caches; it refuses the version running, which installs itself again whenever it runs. `nerack prune` removes every cache not in use, which the next run of its version unpacks again; installed versions stay. Deleting `~/.cache/nerack/` is always safe.

## External Dependencies

Third-party libraries go in `vendor/`, prebuilt, and so do packages exported by other Nerack apps (see [Exporting](#exporting)). Each is a header for your code plus the library itself, flat in `vendor/` or in a folder of its own, as many as the app needs:

* **Files:** `<name>.h`, and the library built for Linux with musl, twice per architecture: `<name>.x86_64.so` for dev and `<name>.x86_64.a` for production builds, and `<name>.aarch64.so` and `.a` for arm64.
* **Which ones you need:** dev needs the `.so` of the machine you develop on, and `nerack build` the `.a` of each architecture it builds for (see [Architectures](#architectures)); a missing one fails with its name.
* **Included, then linked:** a library is in the app when one of its files includes the library's header, as with Nerack's bundled modules; Nerack then links it in dev and in production builds, whether or not your code calls it, along with any library it needs. A library in `vendor/` that nothing includes is left out.
* **Headers:** include them by name (`<cmark.h>`).
* **No sources:** `vendor/` holds no source files.
* **Licenses:** the license files (`LICENSE`, `COPYING`, `NOTICE`) of the libraries the app includes, in their folder or flat as `LICENSE.<name>`, are added to the production build's third-party notices.
* **Calling it:** call into libraries from `run()`/`run_worker()` steps, and register memory a library returns for you to free with `defer_free()`, so it is reclaimed when the run ends (see [memory](#memory)).

Nerack does not build libraries; it uses the ones you give it. Get them however the library is distributed, from a distribution's packages or by building from source, as long as they are built against musl: Nerack brings its own C library, so a library built for glibc (Debian's and Ubuntu's `-dev` packages) does not link, while Alpine's packages, or a build with a musl toolchain, do.

Pipelines run on many threads at once, so call only thread-safe library functions. For a library that is not thread-safe, wrap it in a module whose steps call it through `run_worker()` on one [`.queue`](#run_worker), so its calls run one at a time; [export](#exporting) that module, and other apps can use the library safely through it.

```
vendor/
├── cmark.h
├── cmark.x86_64.so
├── cmark.x86_64.a
├── cmark.aarch64.so
├── cmark.aarch64.a
└── yaml/
    ├── yaml.h
    ├── yaml.x86_64.so
    ├── yaml.x86_64.a
    ├── yaml.aarch64.so
    └── yaml.aarch64.a
```

```c
#include <nerack.h>
#include <cmark.h>

// plain C, called as a step with run_worker(^(){ render_markdown(); })
void render_markdown(){
  string md = context_get_string("markdown");
  char *out = cmark_markdown_to_html(md, strlen(md), 0);
  defer_free(out); // library-owned pointer
  context_set_string("html_content", out);
}
```

Wire it into a pipeline as a `run_worker()` step, so it runs on a worker thread:
```c
run_worker(^(){ render_markdown(); })
```

### Your own C code

Plain C sits beside the code that uses it. A `.c` file at the root, next to `app.c`, is a root library: the app module and every other module may call it, through a header beside it that any file includes with quotes, `#include "pricing.h"`. A `.c` file in a module's folder, next to its `module.c`, is that module's own: only the module's files may call it, and they include its header the same way, `#include "format.h"`. A module's folder comes first, so a module's `format.h` wins over a root `format.h` for that module's files. Project headers are found only with quotes, as in any C project; angle brackets are for Nerack, the C library, and `vendor/` (`<nerack.h>`, `<string.h>`, `<greet.h>`), so a project header never hides one of those, whatever its name.

```
my_app/
├── app.c # includes "pricing.h"
├── pricing.c # plain C every module may call
├── pricing.h
└── modules/
    ├── orders/
    │   ├── module.c # module(){...}, includes "pricing.h"
    │   ├── format.c # plain C only orders may call
    │   └── format.h
    └── billing/
        └── module.c # module(){...}, includes "pricing.h"
```

Only `app.c` and a `module.c` declare `module()`; every other `.c` file registers nothing, it is plain C. Every file may use `nerack.h` (`alloc`, `defer_free`, the context helpers).

**What code may call:**
* Modules work with each other through resources, events, and context, never by calling each other's C, so a module's code that another module needs goes into a root library.
* Every build checks what each file calls: a module calling another module's code, a root library calling into a module, or any file outside the app module calling into `app.c` fails, naming both files.
* Global functions and variables share one namespace, as in any C program, so two files defining the same one fail dev mode and the production build alike, even in different modules; a helper only its own file uses is `static`.
* Dev mode unloads a file's old code when it reloads it, so app code never declares `thread_local` (`_Thread_local`) variables and never hands the C library code to run later: `atexit`, `at_quick_exit`, `pthread_key_create`, `pthread_atfork`, `signal`, `sigaction`, `pthread_create`, `thrd_create`, `timer_create`. Each fails dev mode and the production build alike, naming the file. Per-run state goes in context, background work in a task or `run_worker()`. Vendor libraries may do both.

**Globals:** keep no mutable global state. Pipelines run on many threads at once, so a global written from a step is a data race, and saving its file in dev reloads it and resets it. Globals hold constants; state that changes belongs in a database, and per-run state in context.

**Compiling:**
* In dev, saving a `.c` file reloads its module, nothing else (a root library reloads every module), and saving a header recompiles the files that include it.
* Every file compiles with the same warnings and hardening (`-Wall -Wextra`, stack protection, zero-initialized locals, control-flow protection). Dev mode reports warnings and runs anyway; `nerack build` treats them as errors. A format string that is not a literal is an error in dev too.
* Every file compiles as C23 by default; a file picks another standard in its name, before `.c`: `words.c11.c` compiles as C11 (any of `c89`, `c99`, `c11`, `c17`, `c23`, and their `gnu` forms, such as `gnu11`).

### Exporting

A module whose folder holds an `export.h` is also exported: `nerack build` writes it into `output/` as a package that another app puts in its `vendor/`, with `export.h` as the package's `bar.h`, for both architectures whatever the app itself builds for, since the app using it may be developed on either. The module stays part of its own app as before. `export.h` is the module's public interface, the functions and step macros the using app may call; the module's other headers stay private. The module's own files include it like any of their headers, `#include "export.h"`.

```
my_app/                     output/
├── app.c                   ├── app.x86_64
├── fiz.c                   ├── THIRD_PARTY_LICENSES
├── fiz.h                   ├── bar.h
└── modules/                ├── LICENSE.bar
    └── bar/                ├── bar.x86_64.so
        ├── module.c        ├── bar.x86_64.a
        ├── export.h        ├── bar.aarch64.so
        ├── quad.c          └── bar.aarch64.a
        ├── bar.html
        └── LICENSE
```

Copy a package's files (`bar.*` and `LICENSE.bar`) into the other app's `vendor/`. Its code includes `<bar.h>`, and Nerack links the package like any other vendor library: the `.so` of the machine it is developed on in dev (built with debug info, so `nerack debug` steps into it), each architecture's `.a` in production builds, `LICENSE.bar` into the third-party notices.

A package holds the module's own files and every root library they use (`fiz.c` above), so it works in an app that has none of them. Only what `export.h` declares is visible to the app that uses it; everything else in the package stays inside it, so a root library the package carries never clashes with one of the using app's own, even of the same name. A carried root library's global variables belong to the package's copy: when the module and the exporting app's other code share state through one, they no longer do in the using app, and `nerack build` warns about each such variable.

An exported module is a vendor module in the app that uses it. It keeps its name, and its folder's assets travel inside the package. The app's assets at the root do not: in the using app, the module sees its own assets and the bundled and vendor modules', never that app's root. When its templates use an asset of the exporting app's root, such as `{{< layout}}`, the using app provides one in `overrides/bar/`; a missing partial fails the render with its name and where it was looked for. Document what a module expects. The using app can change anything else from `overrides/bar/` too, like a bundled module (see [Modules and Composition](#modules-and-composition)).

A package carries what it needs, checked by the app that uses it:

* Its `export.h`, which the using app includes as `<name>.h`, must compile on its own. It may include Nerack headers, C library headers, and vendor headers, nothing from the exporting app (not a root header, not another header in the module's folder).
* A package that includes Nerack headers works only with a Nerack whose headers match; after upgrading Nerack, build the exporting app again.
* The vendor libraries and packages it uses must be in the using app's `vendor/` too; a missing one fails with its name. The bundled modules it includes are linked for it, so the using app need not include them.
* A module that includes `tailwind.h` carries its stylesheet, compiled from its own templates with the exporting app's Tailwind configuration, so its pages look the same in the using app, which compiles nothing for it. An `overrides/<name>/` there that includes `tailwind.h` recompiles it with the using app's configuration, from the package's templates (but those the override replaces) and the override's own.
