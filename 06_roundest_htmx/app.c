#include <nerack.h>
#include <http.h>
#include <htmx.h>
#include <sqlite.h>
#include <tailwind.h>

module(){
  sqlite(
    "pokemon_db",
    "file::memory:?cache=shared",
    migrations("create_pokemons_table"),
    seeds("seed_pokemons")
  );

  // Two random challengers, each form naming the other as the loser.
  http("home", "/",
    get(
      sql_query({"pokemon_db", "get_challengers", "challengers"}),
      run(^(){
        table_handle const t = context_get_table("challengers");
        if (table_length(t) < 2) return;
        record_handle const p0 = table_get(t, 0);
        record_handle const p1 = table_get(t, 1);
        record_set_string(p0, "opponent_id", record_get_string(p1, "id"));
        record_set_string(p1, "opponent_id", record_get_string(p0, "id"));
      }),
      html("home", "home_s"),
      http_response("home_s")
    ),
    post(
      validate(
        {"input:winner", positive_integer_valid},
        {"input:loser", positive_integer_valid}
      ),
      sql_query({"pokemon_db", "vote"}),
      http_redirect("app", "home")
    )
  );

  http("results", "/results",
    get(
      sql_query({"pokemon_db", "get_results", "results_data"}),
      html("results", "results_s"),
      http_response("results_s")
    )
  );
}
