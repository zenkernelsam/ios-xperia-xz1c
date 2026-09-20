// -[FMDatabase setMaxBusyRetryTimeInterval:] @ 0x1002388e4
void __cdecl -[FMDatabase setMaxBusyRetryTimeInterval:](FMDatabase *self, SEL a2, double a3)
{
  FMDatabase *v3; // x2
  sqlite3 *db; // x0
  int (__cdecl *v5)(void *, int); // x1

  v3 = self;
  self->_maxBusyRetryTimeInterval = a3;
  db = (sqlite3 *)self->_db;
  if ( db )
  {
    if ( a3 <= 0.0 )
    {
      v5 = 0;
      v3 = 0;
    }
    else
    {
      v5 = (int (__cdecl *)(void *, int))sub_100238918;
    }
    sqlite3_busy_handler(db, v5, v3);
  }
}
