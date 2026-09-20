// -[FMDatabase open] @ 0x1002386b0
bool __cdecl -[FMDatabase open](FMDatabase *self, SEL a2)
{
  void **p_db; // x20
  __int64 v5; // x0

  if ( self->_isOpen )
    return 1;
  p_db = &self->_db;
  if ( self->_db )
    -[FMDatabase close](self, "close");
  v5 = sqlite3_open(-[FMDatabase sqlitePath](self, "sqlitePath"), (sqlite3 **)p_db);
  if ( (_DWORD)v5 )
  {
    NSLog(&CFSTR("error opening!: %d").isa, v5);
    return 0;
  }
  else
  {
    if ( self->_maxBusyRetryTimeInterval > 0.0 )
      -[FMDatabase setMaxBusyRetryTimeInterval:](self, "setMaxBusyRetryTimeInterval:");
    self->_isOpen = 1;
    return 1;
  }
}
