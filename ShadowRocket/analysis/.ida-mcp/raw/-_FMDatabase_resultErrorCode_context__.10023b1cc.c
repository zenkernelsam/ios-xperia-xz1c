// -[FMDatabase resultErrorCode:context:] @ 0x10023b1cc
void __cdecl -[FMDatabase resultErrorCode:context:](FMDatabase *self, SEL a2, int a3, void *a4)
{
  sqlite3_result_error_code((sqlite3_context *)a4, a3);
}
