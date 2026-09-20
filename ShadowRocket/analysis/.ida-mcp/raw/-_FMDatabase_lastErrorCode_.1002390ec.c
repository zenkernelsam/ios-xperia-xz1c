// -[FMDatabase lastErrorCode] @ 0x1002390ec
int __cdecl -[FMDatabase lastErrorCode](FMDatabase *self, SEL a2)
{
  return sqlite3_errcode((sqlite3 *)self->_db);
}
