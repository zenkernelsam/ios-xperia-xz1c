// -[DLWHTTPParser parseData:] @ 0x100019cb0
unsigned __int64 __cdecl -[DLWHTTPParser parseData:](DLWHTTPParser *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x22
  void *v7; // x21
  void *v8; // x20
  __int64 error_pos; // x0

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "bytes");
  v8 = objc_msgSend(v6, "length");
  objc_release(v6);
  if ( (unsigned int)llhttp_execute(&self->hparser, v7, v8) )
  {
    error_pos = llhttp_get_error_pos(&self->hparser);
    if ( error_pos )
      return error_pos - (_QWORD)v7;
  }
  return (unsigned __int64)v8;
}
