// -[FMDatabase valueDouble:] @ 0x10023b040
double __cdecl -[FMDatabase valueDouble:](FMDatabase *self, SEL a2, void *a3)
{
  return sqlite3_value_double((sqlite3_value *)a3);
}
