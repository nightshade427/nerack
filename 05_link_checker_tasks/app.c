#include <nerack.h>
#include <http.h>
#include <sqlite.h>
#include <task.h>

module(){
  sqlite(
    "links_db",
    "file:links.db?mode=rwc",
    {"create_links_table"}
  );

  // Marks the link at {{url}} broken; every way a check can fail runs it.
  routine("mark_broken", {
    sql_query({"links_db", "mark_broken"})
  });

  // Checks one link in the background: the page answers, or the link is broken.
  task("check_link", {
    http_fetch({http_get, "{{url}}", "page"}),
    sql_query({"links_db", "mark_ok"})
  }, .accepts = {"url"},
     .errors = {
       {fetch_not_found, {run_routine("mark_broken")}},
       {fetch_forbidden, {run_routine("mark_broken")}},
       {fetch_internal, {run_routine("mark_broken")}},
       {fetch_bad_gateway, {run_routine("mark_broken")}},
       {fetch_unavailable, {run_routine("mark_broken")}},
       {fetch_gateway_timeout, {run_routine("mark_broken")}},
       {fetch_timeout, {run_routine("mark_broken")}},
       {fetch_refused, {run_routine("mark_broken")}},
       {fetch_dns, {run_routine("mark_broken")}},
       {fetch_tls, {run_routine("mark_broken")}}
     });

  // Every hour, every link is checked again, one task per link.
  cron("recheck_links", "0 * * * *", {
    sql_query({"links_db", "get_links", "links"}),
    queue_task("check_link", .map_key = "links")
  });

  http("home", "/",
    .get = {
      sql_query({"links_db", "get_links", "links"}),
      html("home", "home_s"),
      http_response("home_s")
    },
    .post = {
      validate({"input:url", url_valid, "must be a web address"}),
      sql_query({"links_db", "add_link"}),
      queue_task("check_link"),
      http_redirect("app", "home")
    },
    .errors = {
      {http_bad_request, {http_reroute("home")}}
    }
  );
}
