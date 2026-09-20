// -[DLWOpenConnectSocket sendDTLSFrameWithType:payload:] @ 0x100123ef0
void __cdecl -[DLWOpenConnectSocket sendDTLSFrameWithType:payload:](
        DLWOpenConnectSocket *self,
        SEL a2,
        unsigned __int8 a3,
        id a4)
{
  NSData *v6; // x20
  DLWUdpSocket *v7; // x0
  DLWUdpSocket *v8; // x22
  unsigned int v9; // w23
  char *v10; // x22
  _BYTE *v11; // x23
  NSData *v12; // x21
  ssl_st *dtls_ssl; // x20
  int v14; // w0

  v6 = (NSData *)objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
  if ( v7 )
  {
    v8 = v7;
    v9 = -[DLWOpenConnectSocket dtlsHandshaked](self, "dtlsHandshaked");
    objc_release(v8);
    if ( v9 )
    {
      if ( v6 )
      {
        v10 = -[NSData length](v6, "length");
        v11 = malloc((size_t)(v10 + 1));
        *v11 = a3;
        memcpy(v11 + 1, -[NSData bytes](objc_retainAutorelease(v6), "bytes"), -[NSData length](v6, "length"));
        v12 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytesNoCopy:length:freeWhenDone:",
                  v11,
                  v10 + 1,
                  1));
        objc_release(v6);
        dtls_ssl = self->_dtls_ssl;
        -[NSData bytes](objc_retainAutorelease(v12), "bytes");
        -[NSData length](v12, "length");
        v14 = sub_10035C748(dtls_ssl);
        v6 = v12;
      }
      else
      {
        v14 = sub_10035C748(self->_dtls_ssl);
      }
      if ( v14 >= 1 )
        -[DLWOpenConnectSocket flushDTLSWriteBIO](self, "flushDTLSWriteBIO");
    }
  }
  objc_release(v6);
}
