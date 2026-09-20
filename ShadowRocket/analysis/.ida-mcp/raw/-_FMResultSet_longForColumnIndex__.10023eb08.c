// -[FMResultSet longForColumnIndex:] @ 0x10023eb08
signed __int64 __cdecl -[FMResultSet longForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  return sqlite3_column_int64((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
}
