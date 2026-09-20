// -[DLWTcpStream mitmSendToClientWithBytes:length:] @ 0x10017ec0c
void __cdecl -[DLWTcpStream mitmSendToClientWithBytes:length:](
        DLWTcpStream *self,
        SEL a2,
        const void *a3,
        signed __int64 a4)
{
  __int64 v4; // x29
  __int64 v5; // x30
  unsigned __int64 v9; // x23
  unsigned int v10; // w0
  bool v11; // cf
  _QWORD v12[9]; // [xsp+8h] [xbp-48h] BYREF

  if ( a4 >= 1 )
  {
    v12[7] = v4;
    v12[8] = v5;
    if ( self->mitmSSLRef )
    {
      v9 = 0;
      do
      {
        v12[0] = 0;
        v10 = OpenSSLWrite(&self->mitmSSLRef->var0, (__int64)a3 + v9, a4 - v9, v12);
        v9 += v12[0];
        if ( v10 )
          v11 = 1;
        else
          v11 = v9 >= a4;
      }
      while ( !v11 );
      if ( v10 >> 1 == 2147478745 )
        -[DLWTcpStream close](self, "close");
    }
  }
}
