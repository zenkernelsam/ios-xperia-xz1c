// -[FMResultSet longLongIntForColumnIndex:] @ 0x10023eb58
signed __int64 __cdecl -[FMResultSet longLongIntForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  return sqlite3_column_int64((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
}
