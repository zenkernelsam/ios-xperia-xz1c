// -[FMResultSet intForColumnIndex:] @ 0x10023eab8
int __cdecl -[FMResultSet intForColumnIndex:](FMResultSet *self, SEL a2, int a3)
{
  return sqlite3_column_int((sqlite3_stmt *)-[FMStatement statement](self->_statement, "statement"), a3);
}
