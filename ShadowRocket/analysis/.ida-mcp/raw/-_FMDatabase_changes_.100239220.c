// -[FMDatabase changes] @ 0x100239220
int __cdecl -[FMDatabase changes](FMDatabase *self, SEL a2)
{
  int result; // w0

  if ( self->_isExecutingStatement )
  {
    -[FMDatabase warnInUse](self, "warnInUse");
    return 0;
  }
  else
  {
    self->_isExecutingStatement = 1;
    result = sqlite3_changes((sqlite3 *)self->_db);
    self->_isExecutingStatement = 0;
  }
  return result;
}
