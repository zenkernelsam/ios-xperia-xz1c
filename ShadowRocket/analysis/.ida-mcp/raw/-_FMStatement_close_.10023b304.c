// -[FMStatement close] @ 0x10023b304
void __cdecl -[FMStatement close](FMStatement *self, SEL a2)
{
  sqlite3_stmt *statement; // x0

  statement = (sqlite3_stmt *)self->_statement;
  if ( statement )
  {
    sqlite3_finalize(statement);
    self->_statement = 0;
  }
  self->_inUse = 0;
}
