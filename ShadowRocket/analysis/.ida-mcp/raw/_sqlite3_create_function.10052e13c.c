// _sqlite3_create_function @ 0x10052e13c
// attributes: thunk
int __cdecl sqlite3_create_function(
        sqlite3 *db,
        const char *zFunctionName,
        int nArg,
        int eTextRep,
        void *pApp,
        void (__cdecl *xFunc)(sqlite3_context *, int, sqlite3_value **),
        void (__cdecl *xStep)(sqlite3_context *, int, sqlite3_value **),
        void (__cdecl *xFinal)(sqlite3_context *))
{
  return _sqlite3_create_function(db, zFunctionName, nArg, eTextRep, pApp, xFunc, xStep, xFinal);
}
