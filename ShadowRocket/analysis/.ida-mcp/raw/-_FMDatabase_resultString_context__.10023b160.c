// -[FMDatabase resultString:context:] @ 0x10023b160
void __cdecl -[FMDatabase resultString:context:](FMDatabase *self, SEL a2, id a3, void *a4)
{
  sqlite3_result_text(
    (sqlite3_context *)a4,
    (const char *)objc_msgSend(objc_retainAutorelease(a3), "UTF8String"),
    -1,
    (void (__cdecl *)(void *))0xFFFFFFFFFFFFFFFFLL);
}
