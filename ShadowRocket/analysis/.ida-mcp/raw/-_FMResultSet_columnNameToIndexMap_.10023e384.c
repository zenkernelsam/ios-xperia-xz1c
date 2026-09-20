// -[FMResultSet columnNameToIndexMap] @ 0x10023e384
NSMutableDictionary *__cdecl -[FMResultSet columnNameToIndexMap](FMResultSet *self, SEL a2)
{
  int v3; // w20
  NSMutableDictionary *v4; // x0
  NSMutableDictionary *columnNameToIndexMap; // x8
  __int64 v6; // x21
  NSMutableDictionary *v7; // x22
  NSNumber *v8; // x23
  NSString *v9; // x24
  NSString *v10; // x25

  if ( !self->_columnNameToIndexMap )
  {
    v3 = sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"));
    v4 = (NSMutableDictionary *)objc_msgSend(
                                  objc_alloc((Class)&OBJC_CLASS___NSMutableDictionary),
                                  "initWithCapacity:",
                                  v3);
    columnNameToIndexMap = self->_columnNameToIndexMap;
    self->_columnNameToIndexMap = v4;
    objc_release(columnNameToIndexMap);
    if ( v3 >= 1 )
    {
      v6 = 0;
      do
      {
        v7 = self->_columnNameToIndexMap;
        v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v6));
        v9 = objc_retainAutoreleasedReturnValue(
               +[NSString stringWithUTF8String:](
                 &OBJC_CLASS___NSString,
                 "stringWithUTF8String:",
                 sqlite3_column_name((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), v6)));
        v10 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v9, "lowercaseString"));
        -[NSMutableDictionary setObject:forKey:](v7, "setObject:forKey:", v8, v10);
        objc_release(v10);
        objc_release(v9);
        objc_release(v8);
        v6 = (unsigned int)(v6 + 1);
      }
      while ( v3 != (_DWORD)v6 );
    }
  }
  return objc_retainAutoreleaseReturnValue(self->_columnNameToIndexMap);
}
