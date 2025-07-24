#include <nerack.h>
#include <http.h>
#include <sqlite.h>
#include <pubsub.h>
#include <cookie_auth.h>

module(){
  sqlite(
    "activity_db",
    "file:activity.db?mode=rwc",
    migrations("create_activity_table")
  );

  subscribe("todo_created",
    accepts("user_id", "title"),
    sql_query({"activity_db", "insert_activity"})
  );

  http("activity", "/activity",
    get(
      cookie_logged_in(),
      cookie_session(),
      sql_query({"activity_db", "get_activities", "activities"}),
      html("activity", "activity_s"),
      http_response("activity_s")
    )
  );
}
