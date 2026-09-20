// -[FMDatabase executeStatements:withResultBlock:] @ 0x10023a730
bool __cdecl -[FMDatabase executeStatements:withResultBlock:](FMDatabase *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x20
  sqlite3 *v8; // x22
  const char *v9; // x23
  int (__cdecl *v10)(void *, int, char **, char **); // x2
  int v11; // w20
  char *errmsg; // [xsp+8h] [xbp-38h] BYREF

  errmsg = 0;
  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = -[FMDatabase sqliteHandle](self, "sqliteHandle");
  v9 = (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String");
  objc_release(v7);
  if ( v6 )
    v10 = (int (__cdecl *)(void *, int, char **, char **))FMDBExecuteBulkSQLCallback;
  else
    v10 = 0;
  v11 = sqlite3_exec(v8, v9, v10, v6, &errmsg);
  objc_release(v6);
  if ( errmsg )
  {
    if ( -[FMDatabase logsErrors](self, "logsErrors") )
      NSLog(&CFSTR("Error inserting batch: %s").isa, errmsg);
    if ( errmsg )
      sqlite3_free(errmsg);
  }
  return v11 == 0;
}
