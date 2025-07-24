#include <nerack.h>
#include <http.h>
#include <sqlite.h>
#include <datastar.h>
#include <cookie_auth.h>

module(){
  sqlite(
    "todos_db",
    "file:todo.db?mode=rwc",
    {"create_todos_table"}
  );

  // The page opens an SSE stream on the todos:<user> channel; every change
  // pushes its fragment there, so each of the user's open pages updates.
  http("todos", "/",
    .all = {
      cookie_logged_in(),
      cookie_session()
    },
    .sse = {"todos:{{user_id}}"},
    .get = {
      sql_query({"todos_db", "get_todos", "todos_data"}),
      html("todos", "todos_s"),
      http_response("todos_s")
    },
    .post = {
      validate({"input:title", not_empty_valid, "cannot be empty"}),
      sql_query({"todos_db", "create_todo", "todo_data", .error_on_empty = true}),
      html("todo", "todo_s"),
      datastar("todos:{{user_id}}", .target = "#todos", .mode = datastar_prepend, .elements_key = "todo_s"),
      html("todo_error", "todo_error_s"),
      datastar(.target = "#todo_error", .elements_key = "todo_error_s")
    },
    .errors = {
      {http_bad_request, {
        html("todo_error", "todo_error_s"),
        datastar(.target = "#todo_error", .elements_key = "todo_error_s")
      }}
    }
  );

  http("todo", "/todos/:id",
    .all = {
      cookie_logged_in(),
      cookie_session(),
      validate({"input:id", positive_integer_valid})
    },
    .patch = {
      validate({"input:finished", "^1$", "must be 1", .optional = true}),
      sql_query({"todos_db", "update_todo", "todo_data", .error_on_empty = true}),
      html("todo", "todo_s"),
      datastar("todos:{{user_id}}", .target = "#todo_{{id}}", .mode = datastar_replace, .elements_key = "todo_s")
    },
    .delete = {
      sql_query({"todos_db", "delete_todo", .error_on_empty = true}),
      datastar("todos:{{user_id}}", .target = "#todo_{{id}}", .mode = datastar_remove)
    }
  );
}
