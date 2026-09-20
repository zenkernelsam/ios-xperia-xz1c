// -[FMDatabase valueInt:] @ 0x10023b030
int __cdecl -[FMDatabase valueInt:](FMDatabase *self, SEL a2, void *a3)
{
  return sqlite3_value_int((sqlite3_value *)a3);
}
