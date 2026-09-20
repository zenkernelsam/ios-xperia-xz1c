// -[DLWConfigReader querySummary] @ 0x1001067d0
id __cdecl -[DLWConfigReader querySummary](DLWConfigReader *self, SEL a2)
{
  FMDatabase *v3; // x20
  __int64 v4; // x1
  void *v5; // x20
  FMDatabase *v6; // x22
  id v7; // x21
  void *v8; // x24
  void *v9; // x25
  NSNumber *v10; // x24
  NSNumber *v11; // x22
  FMDatabase *v12; // x23
  id v13; // x22
  void *v14; // x25
  void *v15; // x27
  NSNumber *v16; // x26
  FMDatabase *v17; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase open](v3, "open");
  objc_release(v3);
  v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  v7 = objc_retainAutoreleasedReturnValue(
         -[FMDatabase executeQuery:](
           v6,
           "executeQuery:",
           CFSTR("SELECT section, count(*) AS count FROM config WHERE name != 'COMMENT' GROUP BY section")));
  objc_release(v6);
  if ( (unsigned int)objc_msgSend(v7, "next") )
  {
    do
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "safeStringForColumn:", CFSTR("section")));
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "lowercaseString"));
      objc_release(v8);
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSNumber numberWithInt:](
                &OBJC_CLASS___NSNumber,
                "numberWithInt:",
                objc_msgSend(v7, "intForColumn:", CFSTR("count"))));
      objc_msgSend(v5, "setObject:forKeyedSubscript:", v10, v9);
      objc_release(v10);
      objc_release(v9);
    }
    while ( ((unsigned int)objc_msgSend(v7, "next") & 1) != 0 );
  }
  objc_msgSend(v7, "close");
  v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  objc_msgSend(v5, "setObject:forKeyedSubscript:", v11, CFSTR("mitm"));
  objc_release(v11);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  v13 = objc_retainAutoreleasedReturnValue(
          -[FMDatabase executeQuery:](
            v12,
            "executeQuery:",
            CFSTR("SELECT value FROM config WHERE config MATCH ('section:mitm AND name:hostname')")));
  objc_release(v7);
  objc_release(v12);
  if ( (unsigned int)objc_msgSend(v13, "next") )
  {
    do
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "safeStringForColumn:", CFSTR("value")));
      if ( objc_msgSend(v14, "length") )
      {
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "componentsSeparatedByString:", CFSTR(",")));
        v16 = objc_retainAutoreleasedReturnValue(
                +[NSNumber numberWithUnsignedInteger:](
                  &OBJC_CLASS___NSNumber,
                  "numberWithUnsignedInteger:",
                  objc_msgSend(v15, "count")));
        objc_msgSend(v5, "setObject:forKeyedSubscript:", v16, CFSTR("mitm"));
        objc_release(v16);
        objc_release(v15);
      }
      objc_release(v14);
    }
    while ( ((unsigned int)objc_msgSend(v13, "next") & 1) != 0 );
  }
  objc_msgSend(v13, "close");
  v17 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase close](v17, "close");
  objc_release(v17);
  objc_release(v13);
  return objc_autoreleaseReturnValue(v5);
}
