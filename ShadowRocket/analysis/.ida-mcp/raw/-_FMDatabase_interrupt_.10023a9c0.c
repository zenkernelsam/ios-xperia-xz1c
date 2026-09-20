// -[FMDatabase interrupt] @ 0x10023a9c0
bool __cdecl -[FMDatabase interrupt](FMDatabase *self, SEL a2)
{
  void *db; // x19

  db = self->_db;
  if ( db )
    sqlite3_interrupt((sqlite3 *)-[FMDatabase sqliteHandle](self, "sqliteHandle"));
  return db != 0;
}
