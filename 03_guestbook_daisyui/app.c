#include <nerack.h>
#include <http.h>
#include <sqlite.h>
#include <daisyui.h>

module(){
  sqlite(
    "guestbook_db",
    "file:guestbook.db?mode=rwc",
    {"create_entries_table"},
    {"welcome_seed"}
  );

  http("home", "/",
    .get = {
      sql_query({"guestbook_db", "get_entries", "entries"}),
      html("home", "home_s"),
      http_response("home_s")
    },
    .post = {
      validate(
        {"input:name", not_empty_valid, "tell us who you are"},
        {"input:message", not_empty_valid, "say something"}
      ),
      sql_query({"guestbook_db", "insert_entry"}),
      http_redirect("app", "home")
    },
    .errors = {
      {http_bad_request, {http_reroute("home")}}
    }
  );
}
