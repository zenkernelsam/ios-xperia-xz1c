// -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:] @ 0x100239b88
// local variable allocation has failed, the output may be wrong!
id __cdecl -[FMDatabase executeQuery:withArgumentsInArray:orDictionary:orVAList:shouldBind:](
        FMDatabase *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        char *a6,
        bool a7)
{
  _BOOL8 v7; // x24
  id v12; // x19
  id v13; // x20
  id v14; // x21
  FMResultSet *v15; // x24
  FMStatement *v16; // x0
  FMStatement *v17; // x23
  __int64 v18; // x24
  id v19; // x25
  FMResultSet *v20; // x24
  NSValue *v21; // x25
  sqlite3_stmt *ppStmt; // [xsp+18h] [xbp-48h] BYREF

  v7 = a7;
  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retain(a5);
  if ( !-[FMDatabase databaseExists](self, "databaseExists") )
    goto LABEL_4;
  if ( !self->_isExecutingStatement )
  {
    self->_isExecutingStatement = 1;
    ppStmt = 0;
    if ( v12 && self->_traceExecution )
      NSLog(&CFSTR("%@ executeQuery: %@").isa, self, v12);
    if ( self->_shouldCacheStatements )
    {
      v16 = (FMStatement *)objc_retainAutoreleasedReturnValue(-[FMDatabase cachedStatementForQuery:](self, "cachedStatementForQuery:", v12));
      v17 = v16;
      if ( v16 )
      {
        ppStmt = -[FMStatement statement](v16, "statement");
        -[FMStatement reset](v17, "reset");
        if ( ppStmt )
          goto LABEL_19;
      }
      else
      {
        ppStmt = 0;
        objc_msgSend(0, "reset");
      }
    }
    else
    {
      v17 = 0;
    }
    if ( sqlite3_prepare_v2(
           (sqlite3 *)self->_db,
           (const char *)objc_msgSend(objc_retainAutorelease(v12), "UTF8String"),
           -1,
           &ppStmt,
           0) )
    {
      if ( self->_logsErrors )
      {
        v18 = -[FMDatabase lastErrorCode](self, "lastErrorCode");
        v19 = objc_retainAutoreleasedReturnValue(-[FMDatabase lastErrorMessage](self, "lastErrorMessage"));
        NSLog(&CFSTR("DB Error: %d \"%@\"").isa, v18, v19);
        objc_release(v19);
        NSLog(&CFSTR("DB Query: %@").isa, v12);
        NSLog(&CFSTR("DB Path: %@").isa, self->_databasePath);
      }
      if ( self->_crashOnErrors )
        abort();
      sqlite3_finalize(ppStmt);
      v15 = 0;
      ppStmt = 0;
      self->_isExecutingStatement = 0;
LABEL_27:
      objc_release(v17);
      goto LABEL_28;
    }
LABEL_19:
    if ( v7
      && !-[FMDatabase bindStatement:WithArgumentsInArray:orDictionary:orVAList:](
            self,
            "bindStatement:WithArgumentsInArray:orDictionary:orVAList:",
            ppStmt,
            v13,
            v14,
            a6) )
    {
      v15 = 0;
    }
    else
    {
      if ( !v17 )
      {
        v17 = -[FMStatement init](objc_alloc(&OBJC_CLASS___FMStatement), "init");
        -[FMStatement setStatement:](v17, "setStatement:", ppStmt);
        if ( v12 )
        {
          if ( self->_shouldCacheStatements )
            -[FMDatabase setCachedStatement:forQuery:](self, "setCachedStatement:forQuery:", v17, v12);
        }
      }
      v20 = objc_retainAutoreleasedReturnValue(
              +[FMResultSet resultSetWithStatement:usingParentDatabase:shouldAutoClose:](
                &OBJC_CLASS___FMResultSet,
                "resultSetWithStatement:usingParentDatabase:shouldAutoClose:",
                v17,
                self,
                v7));
      -[FMResultSet setQuery:](v20, "setQuery:", v12);
      v21 = objc_retainAutoreleasedReturnValue(+[NSValue valueWithNonretainedObject:](&OBJC_CLASS___NSValue, "valueWithNonretainedObject:", v20));
      -[NSMutableSet addObject:](self->_openResultSets, "addObject:", v21);
      -[FMStatement setUseCount:](v17, "setUseCount:", (char *)-[FMStatement useCount](v17, "useCount") + 1);
      self->_isExecutingStatement = 0;
      v15 = objc_retain(v20);
      objc_release(v21);
      objc_release(v15);
    }
    goto LABEL_27;
  }
  -[FMDatabase warnInUse](self, "warnInUse");
LABEL_4:
  v15 = 0;
LABEL_28:
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return objc_autoreleaseReturnValue(v15);
}
