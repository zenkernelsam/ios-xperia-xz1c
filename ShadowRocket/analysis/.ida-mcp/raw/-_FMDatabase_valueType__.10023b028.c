// -[FMDatabase valueType:] @ 0x10023b028
int __cdecl -[FMDatabase valueType:](FMDatabase *self, SEL a2, void *a3)
{
  return sqlite3_value_type((sqlite3_value *)a3);
}
