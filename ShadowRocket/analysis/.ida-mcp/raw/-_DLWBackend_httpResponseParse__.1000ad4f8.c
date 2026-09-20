// -[DLWBackend httpResponseParse:] @ 0x1000ad4f8 size=0x6c
signed __int64 __cdecl -[DLWBackend httpResponseParse:](DLWBackend *self, SEL a2, wa_buf_s *a3)
{
  signed __int64 v4; // x20
  unsigned __int64 var2; // x8
  unsigned __int64 v7; // [xsp+8h] [xbp-18h] BYREF

  v7 = 0;
  v4 = -[DLWBackend httpResponseParse:length:processed:](
         self,
         "httpResponseParse:length:processed:",
         a3->var4,
         a3->var2,
         &v7);
  if ( v7 )
  {
    var2 = a3->var2;
    if ( v7 == var2 )
    {
      a3->var2 = 0;
    }
    else if ( v7 < var2 )
    {
      sub_1000C189C(a3, 0);
    }
  }
  return v4;
}