// -[DLWHTTPParser parseBytes:length:] @ 0x100019c58
unsigned __int64 __cdecl -[DLWHTTPParser parseBytes:length:](
        DLWHTTPParser *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  unsigned __int64 v4; // x19
  __int64 error_pos; // x0

  v4 = a4;
  if ( (unsigned int)llhttp_execute(&self->hparser, a3, a4) )
  {
    error_pos = llhttp_get_error_pos(&self->hparser);
    if ( error_pos )
      return error_pos - (_QWORD)a3;
  }
  return v4;
}
