// -[FMDatabase resultLong:context:] @ 0x10023b0ec
void __cdecl -[FMDatabase resultLong:context:](FMDatabase *self, SEL a2, signed __int64 a3, void *a4)
{
  sqlite3_result_int64((sqlite3_context *)a4, a3);
}
