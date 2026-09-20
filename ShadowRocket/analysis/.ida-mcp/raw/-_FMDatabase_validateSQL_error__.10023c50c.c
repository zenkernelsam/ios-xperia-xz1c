// -[FMDatabase validateSQL:error:] @ 0x10023c50c
bool __cdecl -[FMDatabase validateSQL:error:](FMDatabase *self, SEL a2, id a3, id *a4)
{
  id v6; // x21
  sqlite3 *v7; // x22
  const char *v8; // x23
  int v9; // w0
  int v10; // w21
  __int64 v11; // x24
  id v12; // x20
  NSDictionary *v13; // x25
  sqlite3_stmt *ppStmt; // [xsp+8h] [xbp-48h] BYREF

  ppStmt = 0;
  v6 = objc_retain(a3);
  v7 = -[FMDatabase sqliteHandle](self, "sqliteHandle");
  v8 = (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
  objc_release(v6);
  v9 = sqlite3_prepare_v2(v7, v8, -1, &ppStmt, 0);
  v10 = v9;
  if ( a4 && v9 )
  {
    v11 = -[FMDatabase lastErrorCode](self, "lastErrorCode");
    v12 = objc_retainAutoreleasedReturnValue(-[FMDatabase lastErrorMessage](self, "lastErrorMessage"));
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObject:forKey:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObject:forKey:",
              v12,
              NSLocalizedDescriptionKey));
    *a4 = objc_autorelease(
            objc_retainAutoreleasedReturnValue(
              +[NSError errorWithDomain:code:userInfo:](
                &OBJC_CLASS___NSError,
                "errorWithDomain:code:userInfo:",
                NSCocoaErrorDomain,
                v11,
                v13)));
    objc_release(v13);
    objc_release(v12);
  }
  sqlite3_finalize(ppStmt);
  return v10 == 0;
}
