// -[FMDatabase limitFor:value:] @ 0x1002386a0
int __cdecl -[FMDatabase limitFor:value:](FMDatabase *self, SEL a2, int a3, int a4)
{
  return sqlite3_limit((sqlite3 *)self->_db, a3, a4);
}
