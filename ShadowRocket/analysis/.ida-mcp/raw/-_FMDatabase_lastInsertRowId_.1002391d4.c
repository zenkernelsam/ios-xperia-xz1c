// -[FMDatabase lastInsertRowId] @ 0x1002391d4
signed __int64 __cdecl -[FMDatabase lastInsertRowId](FMDatabase *self, SEL a2)
{
  signed __int64 result; // x0

  if ( self->_isExecutingStatement )
  {
    -[FMDatabase warnInUse](self, "warnInUse");
    return 0;
  }
  else
  {
    self->_isExecutingStatement = 1;
    result = sqlite3_last_insert_rowid((sqlite3 *)self->_db);
    self->_isExecutingStatement = 0;
  }
  return result;
}
