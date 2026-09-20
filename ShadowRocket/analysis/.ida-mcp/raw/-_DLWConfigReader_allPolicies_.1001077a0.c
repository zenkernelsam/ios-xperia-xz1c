// -[DLWConfigReader allPolicies] @ 0x1001077a0
id __cdecl -[DLWConfigReader allPolicies](DLWConfigReader *self, SEL a2)
{
  FMDatabase *v3; // x20
  FMDatabase *v4; // x21
  id v5; // x20
  __int64 v6; // x1
  void *v7; // x21
  void *v8; // x22
  void *v9; // x23
  FMDatabase *v10; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase open](v3, "open");
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  v5 = objc_retainAutoreleasedReturnValue(
         -[FMDatabase executeQuery:](
           v4,
           "executeQuery:",
           CFSTR("SELECT option from config WHERE config MATCH ('section:rule OR section:urlrewrite') GROUP BY option")));
  objc_release(v4);
  v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
  if ( (unsigned int)objc_msgSend(v5, "next") )
  {
    do
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringForColumnIndex:", 0));
      if ( objc_msgSend(v8, "length") )
      {
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "uppercaseString"));
        objc_msgSend(v7, "addObject:", v9);
        objc_release(v9);
      }
      objc_release(v8);
    }
    while ( ((unsigned int)objc_msgSend(v5, "next") & 1) != 0 );
  }
  objc_msgSend(v5, "close");
  v10 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
  -[FMDatabase close](v10, "close");
  objc_release(v10);
  objc_msgSend(v7, "sortUsingComparator:", &stru_10071BA90);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
