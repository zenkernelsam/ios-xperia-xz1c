// -[FMDatabase resultDouble:context:] @ 0x10023b0f8
void __cdecl -[FMDatabase resultDouble:context:](FMDatabase *self, SEL a2, double a3, void *a4)
{
  sqlite3_result_double((sqlite3_context *)a4, a3);
}
