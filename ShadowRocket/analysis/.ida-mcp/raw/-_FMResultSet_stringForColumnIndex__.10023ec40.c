// -[FMResultSet stringForColumnIndex:] @ 0x10023ec40
id __cdecl -[FMResultSet stringForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  int v5; // w8
  NSString *v6; // x0

  v5 = sqlite3_column_type((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
  v6 = 0;
  if ( (a3 & 0x80000000) == 0 && v5 != 5 )
  {
    if ( sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement")) <= a3 )
    {
      v6 = 0;
    }
    else
    {
      v6 = (NSString *)sqlite3_column_text((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
      if ( v6 )
        v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v6));
    }
  }
  return objc_autoreleaseReturnValue(v6);
}
