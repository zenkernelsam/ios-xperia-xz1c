// -[FMResultSet hasAnotherRow] @ 0x10023e9c0
bool __cdecl -[FMResultSet hasAnotherRow](FMResultSet *self, SEL a2)
{
  return sqlite3_errcode((sqlite3 *)-[FMDatabase sqliteHandle](self->_parentDB, "sqliteHandle")) == 100;
}
