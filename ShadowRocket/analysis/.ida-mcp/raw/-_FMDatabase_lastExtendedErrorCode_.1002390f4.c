// -[FMDatabase lastExtendedErrorCode] @ 0x1002390f4
int __cdecl -[FMDatabase lastExtendedErrorCode](FMDatabase *self, SEL a2)
{
  return sqlite3_extended_errcode((sqlite3 *)self->_db);
}
