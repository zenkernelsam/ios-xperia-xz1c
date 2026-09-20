// -[FMResultSet typeForColumnIndex:] @ 0x10023f244
int __cdecl -[FMResultSet typeForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  return sqlite3_column_type((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
}
