#include <nerack.h>
#include <http.h>
#include <sqlite.h>
#include <cookie_auth.h>

module(){
  sqlite(
    "todos_db",
    "file:todo.db?mode=rwc",
    {"create_todos_table"}
  );

  // The signed-in user's todos: cookie_logged_in() sends anyone else to the
  // login page and back, and sets user_id, which every query filters by.
  http("todos", "/",
    .all = {
      cookie_logged_in(),
      cookie_session()
    },
    .get = {
      sql_query({"todos_db", "get_todos", "todos_data"}),
      html("todos", "todos_s"),
      http_response("todos_s")
    },
    .post = {
      validate({"input:title", not_empty_valid, "cannot be empty"}),
      sql_query({"todos_db", "create_todo"}),
      http_redirect("app", "todos")
    },
    .errors = {
      {http_bad_request, {http_reroute("todos")}}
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
      sql_query({"todos_db", "update_todo"}),
      http_redirect("app", "todos")
    },
    .delete = {
      sql_query({"todos_db", "delete_todo"}),
      http_redirect("app", "todos")
    }
  );
}
