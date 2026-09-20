// -[FMDatabase resultInt:context:] @ 0x10023b0e0
void __cdecl -[FMDatabase resultInt:context:](FMDatabase *self, SEL a2, int a3, void *a4)
{
  sqlite3_result_int((sqlite3_context *)a4, a3);
}
