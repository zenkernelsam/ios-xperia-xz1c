// -[FMDatabase makeFunctionNamed:arguments:block:] @ 0x10023af4c
void __cdecl -[FMDatabase makeFunctionNamed:arguments:block:](FMDatabase *self, SEL a2, id a3, int a4, id a5)
{
  id v8; // x19
  id v9; // x20
  NSMutableSet *v10; // x0
  NSMutableSet *openFunctions; // x8
  void *v12; // x23

  v8 = objc_retain(a3);
  v9 = objc_retain(a5);
  if ( !self->_openFunctions )
  {
    v10 = +[NSMutableSet new](&OBJC_CLASS___NSMutableSet, "new");
    openFunctions = self->_openFunctions;
    self->_openFunctions = v10;
    objc_release(openFunctions);
  }
  v12 = objc_msgSend(v9, "copy");
  -[NSMutableSet addObject:](self->_openFunctions, "addObject:", v12);
  sqlite3_create_function(
    (sqlite3 *)-[FMDatabase sqliteHandle](self, "sqliteHandle"),
    (const char *)objc_msgSend(objc_retainAutorelease(v8), "UTF8String"),
    a4,
    1,
    v12,
    (void (__cdecl *)(sqlite3_context *, int, sqlite3_value **))FMDBBlockSQLiteCallBackFunction,
    0,
    0);
  objc_release(v12);
  objc_release(v9);
  objc_release(v8);
}
