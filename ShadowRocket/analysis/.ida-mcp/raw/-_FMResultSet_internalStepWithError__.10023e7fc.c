// -[FMResultSet internalStepWithError:] @ 0x10023e7fc
int __cdecl -[FMResultSet internalStepWithError:](FMResultSet *self, SEL a2, id *a3)
{
  __int64 v5; // x0
  __int64 v6; // x20
  NSString *v7; // x22
  FMDatabase *parentDB; // x0
  const char *v10; // x0
  NSDictionary *v11; // x22
  __int64 v12; // [xsp+0h] [xbp-40h]
  __int64 v13; // [xsp+8h] [xbp-38h]

  v5 = sqlite3_step((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"));
  v6 = v5;
  if ( (unsigned int)(v5 - 5) <= 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[FMDatabase databasePath](self->_parentDB, "databasePath"));
    NSLog(&CFSTR("%s:%d Database busy (%@)").isa, "-[FMResultSet internalStepWithError:]", 188, v7);
    objc_release(v7);
    NSLog(&CFSTR("Database busy").isa, v12, v13);
LABEL_3:
    if ( !a3 )
      goto LABEL_8;
    parentDB = self->_parentDB;
    goto LABEL_5;
  }
  if ( (v5 & 0xFFFFFFFE) == 0x64 )
  {
LABEL_7:
    if ( (_DWORD)v6 == 100 )
      return v6;
    goto LABEL_8;
  }
  v10 = sqlite3_errmsg((sqlite3 *)-[FMDatabase sqliteHandle](self->_parentDB, "sqliteHandle"));
  if ( (_DWORD)v6 != 21 )
  {
    if ( (_DWORD)v6 == 1 )
    {
      NSLog(&CFSTR("Error calling sqlite3_step (%d: %s) rs").isa, 1, v10);
      goto LABEL_3;
    }
    NSLog(&CFSTR("Unknown error calling sqlite3_step (%d: %s) rs").isa, v6, v10);
    if ( a3 )
      *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[FMDatabase lastError](self->_parentDB, "lastError")));
    goto LABEL_7;
  }
  NSLog(&CFSTR("Error calling sqlite3_step (%d: %s) rs").isa, 21, v10);
  if ( a3 )
  {
    parentDB = self->_parentDB;
    if ( parentDB )
    {
LABEL_5:
      *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[FMDatabase lastError](parentDB, "lastError")));
      goto LABEL_8;
    }
    v11 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObject:forKey:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObject:forKey:",
              CFSTR("parentDB does not exist"),
              NSLocalizedDescriptionKey));
    *a3 = objc_autorelease(
            objc_retainAutoreleasedReturnValue(
              +[NSError errorWithDomain:code:userInfo:](
                &OBJC_CLASS___NSError,
                "errorWithDomain:code:userInfo:",
                CFSTR("FMDatabase"),
                21,
                v11)));
    objc_release(v11);
  }
LABEL_8:
  if ( self->_shouldAutoClose )
    -[FMResultSet close](self, "close");
  return v6;
}
