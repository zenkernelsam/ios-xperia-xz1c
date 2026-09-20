// -[FMResultSet columnCount] @ 0x10023e36c
int __cdecl -[FMResultSet columnCount](FMResultSet *self, SEL a2)
{
  return sqlite3_column_count((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"));
}
