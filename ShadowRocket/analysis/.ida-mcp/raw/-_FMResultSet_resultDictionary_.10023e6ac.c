// -[FMResultSet resultDictionary] @ 0x10023e6ac
NSDictionary *__cdecl -[FMResultSet resultDictionary](FMResultSet *self, SEL a2)
{
  int v3; // w0
  NSMutableDictionary *v4; // x20
  int v5; // w0
  int v6; // w21
  __int64 v7; // x22
  NSString *v8; // x23
  id v9; // x24

  v3 = sqlite3_data_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"));
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSMutableDictionary dictionaryWithCapacity:](
             &OBJC_CLASS___NSMutableDictionary,
             "dictionaryWithCapacity:",
             v3));
    v5 = sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"));
    if ( v5 >= 1 )
    {
      v6 = v5;
      v7 = 0;
      do
      {
        v8 = objc_retainAutoreleasedReturnValue(
               +[NSString stringWithUTF8String:](
                 &OBJC_CLASS___NSString,
                 "stringWithUTF8String:",
                 sqlite3_column_name((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), v7)));
        v9 = objc_retainAutoreleasedReturnValue(-[FMResultSet objectForColumnIndex:](self, "objectForColumnIndex:", v7));
        -[NSMutableDictionary setObject:forKey:](v4, "setObject:forKey:", v9, v8);
        objc_release(v9);
        objc_release(v8);
        v7 = (unsigned int)(v7 + 1);
      }
      while ( v6 != (_DWORD)v7 );
    }
  }
  else
  {
    NSLog(&CFSTR("Warning: There seem to be no columns in this set.").isa);
    v4 = 0;
  }
  return (NSDictionary *)objc_autoreleaseReturnValue(v4);
}
