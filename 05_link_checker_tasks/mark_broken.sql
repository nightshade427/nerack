update links
set status = 'broken', checked_at = datetime('now')
where url = {{url}};
