// -[FMResultSet columnNameForIndex:] @ 0x10023f26c
id __cdecl -[FMResultSet columnNameForIndex:](FMResultSet *self, SEL a2, int a3)
{
  return +[NSString stringWithUTF8String:](
           &OBJC_CLASS___NSString,
           "stringWithUTF8String:",
           sqlite3_column_name((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3));
}
