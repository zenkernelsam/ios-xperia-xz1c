// -[FMResultSet doubleForColumnIndex:] @ 0x10023ec18
double __cdecl -[FMResultSet doubleForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  return sqlite3_column_double((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
}
