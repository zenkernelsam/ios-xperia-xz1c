// -[FMResultSet UTF8StringForColumnIndex:] @ 0x10023f004
const char *__cdecl -[FMResultSet UTF8StringForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  int v5; // w0

  v5 = sqlite3_column_type((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
  if ( a3 < 0
    || v5 == 5
    || sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement")) <= a3 )
  {
    return 0;
  }
  else
  {
    return (const char *)sqlite3_column_text(
                           (sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"),
                           a3);
  }
}
