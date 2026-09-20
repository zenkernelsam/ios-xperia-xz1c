// -[FMDatabase resultErrorTooBigInContext:] @ 0x10023b1e0
void __cdecl -[FMDatabase resultErrorTooBigInContext:](FMDatabase *self, SEL a2, void *a3)
{
  sqlite3_result_error_toobig((sqlite3_context *)a3);
}
