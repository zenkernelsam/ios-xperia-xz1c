// _sqlite3_exec @ 0x10052e16c
// attributes: thunk
int __cdecl sqlite3_exec(
        sqlite3 *a1,
        const char *sql,
        int (__cdecl *callback)(void *, int, char **, char **),
        void *a4,
        char **errmsg)
{
  return _sqlite3_exec(a1, sql, callback, a4, errmsg);
}
