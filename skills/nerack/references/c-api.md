# C API, plain C, and constants

## Imperative API (in run and run_worker blocks, and the functions they call)

Keep each block to one action and chain several `run()`/`run_worker()` steps for a longer job: the steps are the log (a span each), and errors, repairs, and task resumes work per step. `printf`/`stderr` reach the logs but are a last resort, never the way to trace a job.

```c
typedef char const * string;
typedef struct { int const code; string const message; } error;
typedef struct { void const * const data; size_t const size; } blob;  // blob_handle: blob const*; table_handle, record_handle: opaque

string        context_get_string(string key);  // nullptr if absent; each reads its setter's kind (query/JSON
table_handle  context_get_table(string key);   // numbers and booleans are strings); another kind fails the
blob_handle   context_get_blob(string key);    // run with err_internal. A table is the one in context:
void*         context_get_opaque(string key);  // edits show in later steps
void   context_set_string(string key, string value);
void   context_set_table(string key, table_handle t);
void   context_set_blob(string key, blob_handle b);
void   context_set_opaque(string key, void const * p);  // C only: templates and SQL never see it; dropped at task checkpoints
       // set_* never copy: values must outlive the run (alloc, defer_free, or already in context)
string precision_string(string value, int places);  // {{precision:}}'s code: same output, in run memory
string date_string(string value, string pattern);    // {{date:}}'s code (UTC, English names); "" if absent or unusable

void*  alloc(size_t bytes);                  // freed when the run ends
void   defer_free(void const * p);           // free() a library-owned pointer when the run ends

void   error_set(string key, error e);       // writes error:key; the step finishes, then the nearest handler runs
error const * error_get(string key);         // nullptr when key has no error

table_handle  table_new();                   // table_new/record_new/blob_new live until the run ends; never free them
size_t        table_length(table_handle t);  // an absent table (nullptr) is empty: 0
record_handle table_get(table_handle t, size_t i);  // nullptr if out of range or t is nullptr
void          table_add(table_handle t, record_handle r);  // shares r: a record from another table is in both
void          table_remove(table_handle t, size_t i);

record_handle record_new();
string        record_get_string(record_handle r, string key);  // as context_get_*; nullptr r (absent record) has no fields
table_handle  record_get_table(record_handle r, string key);
blob_handle   record_get_blob(record_handle r, string key);
void*         record_get_opaque(record_handle r, string key);
void          record_set_string(record_handle r, string key, string value);
void          record_set_table(record_handle r, string key, table_handle t);
void          record_set_blob(record_handle r, string key, blob_handle b);
void          record_set_opaque(record_handle r, string key, void const * p);
void          record_remove(record_handle r, string key);  // record_set_*/record_remove on nullptr r: nothing

blob_handle   blob_new(void const * data, size_t size);  // data not copied
```

## Build hooks (`build_hook(hook)` in `module()`)

Runs at build time for each module that includes the declaring one (dev start and asset changes, `nerack build`, exports); what it hands back is served as that module's `public/` files. Skipped while its inputs are unchanged (Nerack version, module, `.minify`, every asset's content). Return `false` after printing why, which fails the start or build.

```c
typedef bool (*build_proc)(build_context const * b);
// b->command   the running command's name, for messages
// b->unit      the module being built
// b->dir       an empty working folder
// b->minify    true for nerack build and exports
// b->assets(b, asset_proc, ctx)  each asset the module sees: asset_proc(module, key, variant, type, data, size, ctx);
//                                 variant is an engine infix ("postgres") or nullptr
// b->host_dir(module)            a bundled module's build-time files folder, or nullptr
// b->output(b, path, file)       serve file (written under b->dir) as public/<path>
```

## Plain C

- A `.c` at the root is a root library every module may call; a `.c` in a module folder (`modules/<name>/`) is that module's own. Include project headers with quotes (`#include "pricing.h"`; a module's folder comes before the root); `<...>` is for Nerack, the C library, and `vendor/`.
- Only `app.c` and `module.c` declare `module()`. Modules never call each other's C: a module calling another module's code, a root library calling a module, or anything outside `app` calling `app.c` fails the build. Global symbols are one namespace; keep file-only helpers `static`.
- App code never declares `thread_local` and never calls `atexit`, `at_quick_exit`, `pthread_key_create`, `pthread_atfork`, `signal`, `sigaction`, `pthread_create`, `thrd_create`, or `timer_create` (dev mode unloads old code on reload): each fails dev mode and the build. Per-run state goes in context, background work in a task or `run_worker()`. Vendor libraries may do both.
- A `.c` compiles as C23 unless its name picks a standard (`words.c11.c`).
- `vendor/` holds prebuilt libraries (`name.h`, and per architecture `name.<arch>.so` for dev and `name.<arch>.a` for production, `<arch>` being `x86_64` or `aarch64`), flat or a folder each, never source. Dev needs the `.so` of the machine developed on, `nerack build` the `.a` of each architecture in `.nerack/arch`. Nerack does not build them: take them from the library's distribution or build from source, against musl for Linux on that architecture (Alpine packages work; Debian/Ubuntu `-dev` packages are glibc and do not link). Include as `<name.h>`: a library is in the app only when a file includes its header (as with bundled modules), then linked whole with anything it needs; one nothing includes is left out. Call from `run_worker()`, and register library allocations with `defer_free()`.
- Pipelines run on many threads at once: keep no mutable globals (a dev reload also resets them), and call only thread-safe library functions. Wrap a library that is not thread-safe in a module whose steps call it with `run_worker(^(){ fn(); }, .queue = "lib")`, so calls run one at a time, and export that module for other apps.
- An `export.h` beside `module.c` exports the module: `nerack build` writes `output/<name>.h`, `LICENSE.<name>`, and `<name>.<arch>.so` and `.a` for both architectures, for another app's `vendor/`. A module including `tailwind.h` ships its own stylesheet (from its templates, the exporting app's Tailwind configuration); the using app's `overrides/<name>/` with `tailwind.h` recompiles it from the package's templates and its own. `export.h` may include only Nerack, C library, and vendor headers. The package carries the root libraries the module uses and its own folder's assets, not the app's root assets: a using app supplies any it expects (such as `layout`) in `overrides/<name>/`.
- Every file compiles with `-Wall -Wextra`, stack protection, and zero-initialized locals; a non-literal format string is an error even in dev, and `nerack build` fails on any warning.

## Constants

Fetch methods: `fetch_get fetch_post fetch_put fetch_patch fetch_delete`.
Fetch errors (`fetch_error`): 1000 + the remote status (`fetch_bad_request`1400 `fetch_unauthorized`1401 `fetch_forbidden`1403 `fetch_not_found`1404 `fetch_conflict`1409 `fetch_too_many_requests`1429 `fetch_internal`1500 `fetch_bad_gateway`1502 `fetch_unavailable`1503 `fetch_gateway_timeout`1504; any other as its number, `1418`), and no response: `fetch_timeout`1601 `fetch_refused`1602 `fetch_dns`1603 `fetch_tls`1604 `fetch_too_many_redirects`1605.
Status: `http_ok`200 `http_created`201 `http_redirected`302 `http_bad_request`400 `http_unauthorized`401 `http_forbidden`403 `http_not_found`404 `http_internal`500.
Mime: `mime_html mime_text mime_event_stream mime_json mime_javascript`.
Datastar modes: `datastar_outer datastar_inner datastar_replace datastar_prepend datastar_append datastar_before datastar_after datastar_remove`.
Validators (`nerack.h`): `not_empty_valid alpha_valid alphanumeric_valid slug_valid integer_valid positive_integer_valid float_valid percent_valid email_valid uuid_valid user_valid date_valid time_valid datetime_valid zip_valid phone_valid cron_valid token_valid base64_valid bool_valid yes_no_valid on_off_valid`; (`http.h`): `no_html_valid url_valid ipv4_valid hex_color_valid`. Custom: `#define sku_valid "^[A-Z]{3}-[0-9]{4}$"`.
