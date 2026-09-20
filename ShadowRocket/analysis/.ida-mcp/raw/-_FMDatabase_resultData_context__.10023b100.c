// -[FMDatabase resultData:context:] @ 0x10023b100
void __cdecl -[FMDatabase resultData:context:](FMDatabase *self, SEL a2, id a3, void *a4)
{
  id v5; // x20
  const void *v6; // x21
  int v7; // w22

  v5 = objc_retain(objc_retainAutorelease(a3));
  v6 = objc_msgSend(v5, "bytes");
  v7 = (unsigned int)objc_msgSend(v5, "length");
  objc_release(v5);
  sqlite3_result_blob((sqlite3_context *)a4, v6, v7, (void (__cdecl *)(void *))0xFFFFFFFFFFFFFFFFLL);
}
