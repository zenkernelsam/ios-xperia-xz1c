// -[FMStatement reset] @ 0x10023b334
void __cdecl -[FMStatement reset](FMStatement *self, SEL a2)
{
  sqlite3_stmt *statement; // x0

  statement = (sqlite3_stmt *)self->_statement;
  if ( statement )
    sqlite3_reset(statement);
  self->_inUse = 0;
}
