// -[FMDatabase resultErrorNoMemoryInContext:] @ 0x10023b1d8
void __cdecl -[FMDatabase resultErrorNoMemoryInContext:](FMDatabase *self, SEL a2, void *a3)
{
  sqlite3_result_error_nomem((sqlite3_context *)a3);
}
