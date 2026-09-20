// -[DLWBackend httpResponseParse:length:processed:] @ 0x1000ad564 size=0xc8
signed __int64 __cdecl -[DLWBackend httpResponseParse:length:processed:](
        DLWBackend *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        unsigned __int64 *a5)
{
  int v9; // w24
  __int64 error_pos; // x23
  unsigned __int64 v11; // x8
  signed __int64 result; // x0
  unsigned int v13; // w0

  v9 = llhttp_execute(&self->parser101, a3, a4);
  if ( v9 )
    error_pos = llhttp_get_error_pos(&self->parser101);
  else
    error_pos = 0;
  if ( -[DLWBackend switchingProtocols](self, "switchingProtocols") == 2 )
  {
    v11 = error_pos - (_QWORD)a3;
    if ( !error_pos )
      v11 = a4;
    result = 1;
  }
  else if ( v9 != 21 && v9 )
  {
    v11 = 0;
    result = 2;
  }
  else
  {
    v13 = -[DLWBackend switchingProtocols](self, "switchingProtocols");
    v11 = error_pos - (_QWORD)a3;
    if ( !error_pos )
      v11 = a4;
    if ( v13 == 1 )
    {
      v11 = 0;
      result = 2;
    }
    else
    {
      result = 0;
    }
  }
  *a5 = v11;
  return result;
}