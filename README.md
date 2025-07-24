![Nerack C](./images/nerack_scene.png)

## Why Nerack

Nerack is a declarative, protocol-agnostic framework for network apps in C. Instead of writing handlers, you declare pipelines of steps, and Nerack runs them as fast, non-blocking C. The whole toolchain is one binary.

* **Protocols:** HTTP and NomadNet are bundled, with Gemini, Finger, SMTP, and others coming as modules, and you can write your own. One app can serve several at once, and a pipeline can cross them, so a message that arrives over NomadNet might be pushed to browsers over SSE as it happens.
* **Realtime hypermedia:** HTML or Micron over the wire with SSE, Datastar, and htmx, even over protocols like NomadNet that have no push of their own.
* **Durable tasks and events:** tasks resume after a crash, and events are delivered at least once, with no Temporal or other workflow engine to run.
* **Self-contained systems:** a module owns everything for its slice of the app, from its databases and schemas to its pages, tasks, and events. Modules talk to each other only through events and links to each other's pages, and the compiler enforces that.
* **Authentication:** cookie sessions over HTTP and identity-based sign-in over NomadNet are bundled and share the same users, and you can write WebAuthn, OTP, SSO, or any other scheme as a module.
* **Databases:** SQLite is bundled, with Postgres, MySQL, Redis, DuckDB, and others coming as modules, and you can write your own. One app can use several, with multi-tenancy built in, so a pipeline might read users from a shared database and notes from a per-user one.
* **Performance:** C speed, and steps read like plain code but never block.
* **Debugging:** the debugger knows about pipelines. Break on a step, inspect the whole context, and step from one step to the next, in the terminal or your editor.
* **Introspection:** `nerack info` shows every resource, event, pipeline, and database in the app, which module each belongs to, and what you changed in bundled modules.
* **Testing:** scenarios swap in mocks, seeds, or any other file, so tests run against real protocols with your usual HTTP or browser tools and need no outside services.
* **Observability:** every step emits OpenTelemetry spans, logs, and errors, with no instrumentation code.
* **Developer experience:** low boilerplate, no manual memory or concurrency management, no function coloring, hot reloading, and mistakes caught before the app starts.
* **Develop anywhere:** Linux, Mac, or Windows, on Intel/AMD or Arm, and deploy to Linux servers of either kind, such as AWS Graviton on Arm.
* **Bundled modules:** HTTP, NomadNet, SQLite; HTML, Markdown, JSON, and Micron templates; Datastar, htmx, Tailwind, daisyUI; session auth for HTTP and NomadNet; pub/sub; background and cron tasks.

---

## Table of Contents
* [Quick Start](#quick-start)
* [Philosophy](#philosophy)
* [Tooling](#tooling)
  * [Supported Machines](#supported-machines)
  * [Setup](#setup)
  * [Development Environment](#development-environment)
  * [Introspection](#introspection)
  * [Coding Agents](#coding-agents)
  * [Debugging](#debugging)
  * [Testing](#testing)
  * [Deployment](#deployment)
  * [Observability](#observability)
* [Built With](#built-with)
* [Meet Nerack](#meet-nerack)
* [License](#license)
* **Documentation**
  * [Guide](./GUIDE.md): build a todo app one concept at a time
  * [Reference](./REFERENCE.md): full options for every step, helper, and field

---

## Quick Start

Download the binary, make a folder for the project (the project root), and run `nerack` in it.

```bash
mkdir myapp && cd myapp
nerack
```

The first run sets the project up (see [Setup](#setup)), writes this starter `app.c`, and starts the dev server on http://localhost:3000. Edit it in any editor and every save shows up in the browser (see [Development Environment](#development-environment)).

```c
#include <nerack.h>
#include <http.h>

module(){
  text_template("hello",
    "Hello, world"
  );
  http("home", "/",
    get(
      text("hello", "hello"),
      http_response("hello", .mime = mime_text)
    )
  );
}
```

`text_template()` declares a template called `hello`. `http()` declares the `home` resource at `/`, whose GET pipeline renders that template into the context key `hello` and sends it back as plain text. `http()` comes from `http.h`, not the core. The [Guide](./GUIDE.md) walks through a full app step by step.

---

## Philosophy

An application is a data transformation. Input comes in, gets transformed, and goes out. Nerack organizes that work as pipelines, ordered lists of steps that turn a request into a response.

### Steps

Steps are the primitive. A step is declarative, describing what should happen rather than how. Steps run in order, and the next one starts only once the current one resolves. When a step finishes, context holds the values it promised. If it can't deliver them, it raises an error, and an error or repair pipeline takes over. Every step is traced and logged on its own.

### The DSL is C

Apps are written in a declarative DSL that is C: modules, resources, and pipelines are C code, checked by the C compiler and edited and debugged with C tools.

### Built on Standards

The assets are standard formats: SQL, JSON, Markdown, HTML, CSS, JS, Micron. Business logic is plain C. The tooling is standard too: LLDB for debugging, clangd for editing, OpenTelemetry for observability.

### Everything is a String

The protocols and formats Nerack speaks are text: HTTP, NomadNet, Micron, HTML, Markdown, JSON, SQL. The pipeline context stores and passes data as strings. Context values are interpolated into SQL, templates, and URLs with `{{context_key}}`.

### CLAD

Four principles:

* **(C)omposable:** small, independent steps chain into feature pipelines.
* **(L)ocality of Behavior:** behavior is apparent from reading the code. SQL, templates, and logic for a feature live together, not spread across model, view, and controller trees.
* **(A)utonomous:** each module owns its schemas, migrations, seeds, resources, UI, and logic, and the compiler enforces the boundaries.
* **(D)omain Based:** each module owns one slice of the app. A `todos` module defines everything related to todos and nothing else.

Inspired by:

* [Data Oriented Design](https://youtu.be/rX0ItVEVjHc)
* [A Philosophy of Software Design](https://youtu.be/bmSAYlu0NcY)
* [CUPID](https://youtu.be/cyZDLjLuQ9g)
* [Self-Contained Systems](https://youtu.be/Jjrencq8sUQ)
* [Locality of Behavior](https://htmx.org/essays/locality-of-behaviour)

---

## Tooling

### Supported Machines

Develop on Linux, Mac, or Windows, on Intel/AMD or Arm, and deploy to Linux servers of either kind, including Arm servers such as AWS Graviton.

On Mac or Windows, Nerack runs in a lightweight Linux environment (OrbStack or Lima on Mac, WSL on Windows). It behaves the same everywhere, and nothing is emulated.

The development machine needs a glibc-based Linux such as Ubuntu, Debian, or Fedora, which is what those environments give you by default, but the apps Nerack builds run on any Linux.

### Setup

`nerack` sets a project up the first time it runs, so a new project and a fresh clone both start with one command:
```bash
git clone https://example.com/myapp.git && cd myapp
nerack
```

A new project is pinned to the version of Nerack that created it. Commit the files it writes, and everyone on the project uses the same version; `nerack pin` moves the project to a newer one.
```bash
nerack pin
```

`nerack help` lists every command.

### Development Environment

Running `nerack` in the project root starts dev mode: it compiles what changed since the last run, serves the app on port 3000, and prints requests and errors to the console.
```bash
nerack
```

Edit `.c` files and assets with any editor. Saving recompiles what changed, hot-reloads it, and patches open pages without losing their state. Warnings show in the console and on the page without stopping the app, and a file that fails to compile leaves the previous version running while the rest of the app keeps serving. `nerack lsp` runs a language server configured for the project; point your editor's LSP client at it.
```bash
nerack lsp
```

An editor that already runs its own clangd works too, with no setup.

### Introspection

`nerack info` shows the app's surface: every resource and event with the module it belongs to, and the modules. Detail commands go deeper, for the whole app or one module: `nerack info module todos`, and `nerack info resources`, `events`, `tasks`, `routines`, `dbs` (tables, columns, and the columns each query returns), or `overrides`. Add `--json` for scripts and coding agents.
```bash
nerack info
```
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

### Coding Agents

Setup installs Nerack's skills for Claude Code and other coding agents: `nerack` for writing apps, `nerack-cli` for running, checking, and building them, and `nerack-deploy` for shipping them as a binary or a Docker image. An agent loads a skill only when the task calls for it, so the reference costs nothing in a session that does not need it, and setup never touches your agent's instructions file.

### Debugging

The debugger knows about pipelines. Put a breakpoint on a step's line and the app stops when a request reaches that step, with the whole context to inspect, nested tables and records included. Stepping goes to the pipeline's next step rather than into Nerack's own code, and steps into your C only when you ask. Use it from the terminal, or from your editor's debugger through `nerack dap`.
```bash
nerack debug
```

### Testing

Test an app from the outside, over its protocols, with any HTTP or browser testing tool, such as [Hurl](https://hurl.dev) for requests and responses or [Playwright](https://playwright.dev) for real-browser flows. `nerack test` runs the app for testing. It's as strict as `nerack build`, and every run gets fresh copies of the databases, migrated and seeded, which are dropped when it stops. It reads `.env.test` on top of `.env`, so `PORT=3001` there keeps it out of dev mode's way on 3000.

`nerack test <scenario>` also swaps in the scenario's own files, such as mocks for what steps would put in context, seeds, or any other asset. Tests don't need outside services or hand-made data.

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

### Deployment

For production, `nerack build` compiles the app into one optimized Linux binary, `output/app.x86_64`, with every module and asset embedded. It's stricter than dev mode: a warning dev mode lets through fails the build, naming the file.
```bash
nerack build
```

The binary needs nothing else on the server, not even Docker. Copy it over and run it. It targets x86_64 by default, and any machine can build it for Arm servers such as AWS Graviton too.
```bash
./app.x86_64
```

To ship an image instead, `nerack docker` builds the same binary into a Docker image named after the project, ready to run, push to a registry, or deploy. The first run writes a starter `Dockerfile` and `compose.yml` for you to commit and change.
```bash
nerack docker
docker compose up
```

For HTTPS on a single server, set `TLS_DOMAINS` to your domain. Nerack gets a certificate from Let's Encrypt and keeps it renewed, so there's no proxy to set up. With several servers, put a load balancer in front to handle TLS instead. Run one process per host; it already uses every core.

To scale, run the same binary on machines of different sizes and send each its share of routes, such as image processing to larger machines, with no module split out into a service of its own.

### Observability

Every step reports itself to OpenTelemetry over OTLP, so there's nothing to instrument. Data goes to a collector on localhost at the standard port by default, so running SigNoz, Jaeger, or any other OpenTelemetry backend locally is enough. If none is running, Nerack says so and carries on.

---

## Built With

| | |
|---|---|
| [C](https://en.cppreference.com/w/c) | Language |
| [musl](https://musl.libc.org/) | libc |
| [mimalloc](https://github.com/microsoft/mimalloc) | Memory allocator |
| [libuv](https://libuv.org/) | Async I/O |
| [h2o](https://h2o.examp1e.net/) | HTTP server and client |
| [md4c](https://github.com/mity/md4c) | Markdown |
| [OpenSSL](https://www.openssl.org/) | TLS and cryptography |
| [SQLite](https://sqlite.org/) | Database |
| [bzip2](https://sourceware.org/bzip2/) | Compression |
| [clang](https://clang.llvm.org/) | Compiler |
| [lld](https://lld.llvm.org/) | Linker |
| [clangd](https://clangd.llvm.org/) | Language server |
| [LLDB](https://lldb.llvm.org/) | Debugger |
| [OpenTelemetry](https://opentelemetry.io/) | Telemetry |
| [Tailwind CSS](https://tailwindcss.com/) | CSS |
| [daisyUI](https://daisyui.com/) | UI components |
| [htmx](https://htmx.org/) | Hypermedia |
| [Datastar](https://data-star.dev/) | Reactive hypermedia |

---

## Meet Nerack

Nerack is also the name of the mascot.

<p>
  <img src="./images/nerack.png" alt="Nerack, a round glowing mascot" width="200">
  <img src="./images/nerack_c.png" alt="Nerack holding a glowing C" width="250">
</p>

---

## License

Nerack is released under the [MIT License](./LICENSE). The Nerack mascot artwork is licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
