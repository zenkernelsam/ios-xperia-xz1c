// -[FMDatabase close] @ 0x100238820
bool __cdecl -[FMDatabase close](FMDatabase *self, SEL a2)
{
  sqlite3 *db; // x0
  __int64 v4; // x0
  sqlite3_stmt *stmt; // x0
  sqlite3_stmt *v6; // x21

  -[FMDatabase clearCachedStatements](self, "clearCachedStatements");
  -[FMDatabase closeOpenResultSets](self, "closeOpenResultSets");
  db = (sqlite3 *)self->_db;
  if ( db )
  {
    v4 = sqlite3_close(db);
    if ( (unsigned int)(v4 - 5) > 1 )
      goto LABEL_7;
    stmt = sqlite3_next_stmt((sqlite3 *)self->_db, 0);
    if ( stmt )
    {
      v6 = stmt;
      do
      {
        NSLog(&CFSTR("Closing leaked statement").isa);
        sqlite3_finalize(v6);
        v6 = sqlite3_next_stmt((sqlite3 *)self->_db, 0);
      }
      while ( v6 );
      v4 = sqlite3_close((sqlite3 *)self->_db);
      if ( (unsigned int)(v4 - 5) > 1 )
      {
LABEL_7:
        if ( (_DWORD)v4 )
          NSLog(&CFSTR("error closing!: %d").isa, v4);
      }
    }
    self->_db = 0;
    self->_isOpen = 0;
  }
  return 1;
}
