// -[FMDatabase valueLong:] @ 0x10023b038
signed __int64 __cdecl -[FMDatabase valueLong:](FMDatabase *self, SEL a2, void *a3)
{
  return sqlite3_value_int64((sqlite3_value *)a3);
}
