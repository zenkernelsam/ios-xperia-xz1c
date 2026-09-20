// -[FMResultSet dataForColumnIndex:] @ 0x10023ee20
id __cdecl -[FMResultSet dataForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  int v5; // w8
  NSData *v6; // x0
  const void *v7; // x21
  int v8; // w0

  v5 = sqlite3_column_type((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
  v6 = 0;
  if ( (a3 & 0x80000000) == 0 && v5 != 5 )
  {
    if ( sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement")) > a3
      && (v7 = sqlite3_column_blob((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3),
          v8 = sqlite3_column_bytes((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3),
          v7) )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v7, v8));
    }
    else
    {
      v6 = 0;
    }
  }
  return objc_autoreleaseReturnValue(v6);
}
