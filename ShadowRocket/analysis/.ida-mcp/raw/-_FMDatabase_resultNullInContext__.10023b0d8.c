// -[FMDatabase resultNullInContext:] @ 0x10023b0d8
void __cdecl -[FMDatabase resultNullInContext:](FMDatabase *self, SEL a2, void *a3)
{
  sqlite3_result_null((sqlite3_context *)a3);
}
