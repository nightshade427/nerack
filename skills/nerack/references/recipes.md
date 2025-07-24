# Recipes

```c
// Custom validation beyond regex
validate({"input:username", user_valid, "3–32 letters, digits, or _, starting with a letter"}),
sql_query({"users_db", "find_username", "existing_data"}),
run(^(){ if (table_length(get("existing_data")) > 0) error_set("username", (error){err_invalid, "already taken"}); }),

// Signed-in resource with a per-user database
sqlite("notes_db", "file:{{user_id}}_notes.db?mode=rwc", {"create_notes_table"});
http("notes", "/notes", .all = {cookie_logged_in(), cookie_session()}, .get = { ... });

// htmx: a fragment for htmx requests, the full page otherwise
html("todos_fragment", "page_s", .if_context_key = "is_htmx"),
html("todos_page", "page_s", .unless_context_key = "is_htmx"),
http_response("page_s")

// JSON for an API client: the template decides the shape (JSONC: trailing commas are fine)
json_template("todos_api",
  "["
    "{{#todos_data}}"
    "{\"id\": {{id}}, \"title\": {{title}}, \"url\": {{url:todos:api_todo}}},"
    "{{/todos_data}}"
  "]"
);
http("api_todos", "/api/todos",
  .get = {sql_query({"todos_db", "get_todos", "todos_data"}), json("todos_api", "todos_s"), http_response("todos_s", .mime = mime_json)}
);

// JSON for one item: an object, not an array of one
json_template("todo_api",
  "{{#todo_d}}{\"id\": {{id}}, \"title\": {{title}}}{{/todo_d}}"
);
http("api_todo", "/api/todos/:id",
  .all = {validate({"input:id", positive_integer_valid})},
  .get = {sql_query({"todos_db", "get_todo", "todo_d", .error_on_empty = true}), json("todo_api", "todo_s"), http_response("todo_s", .mime = mime_json)}
);

// Outbound call failures: remote statuses are 1000 + status, no response is 16xx
http("weather", "/weather",
  .get = {http_fetch({http_get, "https://api.weather.dev/now", "weather_data"}), html("weather", "weather_s"), http_response("weather_s")},
  .errors = {{fetch_not_found, {html("no_weather", "weather_s"), http_response("weather_s")}},
             {fetch_timeout, {html("weather_down", "weather_s"), http_response("weather_s", .status = http_internal)}}},
  .repairs = {{fetch_unauthorized, {run(^(){ refresh_weather_token(); })}}}
);

// A routine runs inline in the caller's context: count_d is there for the next step
routine("count_todos", {sql_query({"todos_db", "count_todos", "count_d"})});
// in a pipeline: run_routine("count_todos"), html("summary", "summary_s")

// A library that is not thread-safe: one queue, one call at a time
run_worker(^(){ render_with_legacy_lib(); }, .queue = "legacy_lib")

// Concurrent outbound calls, then a durable background job and a daily one
http_fetch({http_get, "https://api.weather.dev/now", "weather_data"}, {http_get, "https://api.quotes.dev/random", "quote_data"}),
queue_task("notify_new_todo"),
json_template("notify", "{\"text\": \"New todo: {{title}}\"}");
task("notify_new_todo", {
  json("notify", "notify_j"),
  http_fetch({http_post, "https://api.push.dev/notify", .body_key = "notify_j", .mime = mime_json})
}, .accepts = {"title"});
cron("daily_digest", "0 8 * * *", {sql_query({"todos_db", "digest"})});

// Blocking third-party C on the thread pool
run_worker(^(){ char * const out = cmark_markdown_to_html(get("md"), strlen(get("md")), 0); defer_free(out); set_string("md_s", out); })
```
