// -[FMResultSet columnIndexIsNull:] @ 0x10023efa8
bool __cdecl -[FMResultSet columnIndexIsNull:](FMResultSet *self, SEL a2, int a3)
{
  return sqlite3_column_type((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3) == 5;
}
