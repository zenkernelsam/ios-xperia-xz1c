// -[DLWConfigReader removeObjectAtIds:] @ 0x100106fd8
void __cdecl -[DLWConfigReader removeObjectAtIds:](DLWConfigReader *self, SEL a2, id a3)
{
  id v4; // x19
  NSLock *v5; // x21
  FMDatabase *v6; // x21
  NSMutableArray *v7; // x21
  unsigned __int64 v8; // x23
  void *v9; // x22
  NSString *v10; // x23
  FMDatabase *v11; // x24
  FMDatabase *v12; // x24
  NSLock *v13; // x20

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "count") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
    -[NSLock lock](v5, "lock");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
    -[FMDatabase open](v6, "open");
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSMutableArray arrayWithCapacity:](
             &OBJC_CLASS___NSMutableArray,
             "arrayWithCapacity:",
             objc_msgSend(v4, "count")));
    if ( objc_msgSend(v4, "count") )
    {
      v8 = 0;
      do
      {
        -[NSMutableArray addObject:](v7, "addObject:", CFSTR("?"));
        ++v8;
      }
      while ( v8 < (unsigned __int64)objc_msgSend(v4, "count") );
    }
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableArray componentsJoinedByString:](v7, "componentsJoinedByString:", CFSTR(",")));
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("DELETE FROM config WHERE docid IN (%@)"),
              v9));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
    -[FMDatabase executeUpdate:withArgumentsInArray:](v11, "executeUpdate:withArgumentsInArray:", v10, v4);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader db](self, "db"));
    -[FMDatabase close](v12, "close");
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader lock](self, "lock"));
    -[NSLock unlock](v13, "unlock");
    objc_release(v13);
    objc_release(v10);
    objc_release(v9);
    objc_release(v7);
  }
  objc_release(v4);
}
