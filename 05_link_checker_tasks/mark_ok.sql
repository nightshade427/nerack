update links
set status = 'ok', checked_at = datetime('now')
where url = {{url}};
