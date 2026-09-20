// -[DLWOpenConnectSocket doDTLSHandshake] @ 0x100123c74
void __cdecl -[DLWOpenConnectSocket doDTLSHandshake](DLWOpenConnectSocket *self, SEL a2)
{
  __int64 v3; // x0
  DLWLogger *v4; // x20
  NSString *v5; // x21
  __int64 v6; // x0
  DLWLogger *v7; // x20
  NSString *v8; // x21
  __int64 v9; // x20
  __int64 v10; // x0
  DLWLogger *v11; // x21
  NSString *v12; // x22
  _BYTE v13[120]; // [xsp+20h] [xbp-B0h] BYREF

  if ( !-[DLWOpenConnectSocket dtlsHandshaked](self, "dtlsHandshaked") )
  {
    v3 = sub_10035BF6C(self->_dtls_ssl);
    if ( (_DWORD)v3 == 1 )
    {
      if ( byte_100804E10 == 1 )
      {
        v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v4,
          "log:format:",
          2,
          CFSTR("openconnect <%@> DTLS Pass 2 (Resumption) handshake success!"),
          v5);
        objc_release(v5);
        objc_release(v4);
      }
      -[DLWOpenConnectSocket setDtlsHandshaked:](self, "setDtlsHandshaked:", 1);
      -[DLWOpenConnectSocket setDtlsConnected:](self, "setDtlsConnected:", 1);
      -[DLWOpenConnectSocket setupDTLSTimer](self, "setupDTLSTimer");
    }
    else
    {
      v6 = sub_10035CD3C(self->_dtls_ssl, v3);
      if ( (v6 & 0xFFFFFFFE) == 2 )
      {
        if ( byte_100804E10 == 1 )
        {
          v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v7,
            "log:format:",
            3,
            CFSTR("openconnect <%@> DTLS handshake WANT_READ/WANT_WRITE"),
            v8);
          objc_release(v8);
          objc_release(v7);
        }
        -[DLWOpenConnectSocket flushDTLSWriteBIO](self, "flushDTLSWriteBIO");
      }
      else
      {
        v9 = v6;
        v10 = sub_1002C8D14(v6);
        sub_1002C94F4(v10, v13, 120);
        if ( byte_100804E10 == 1 )
        {
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v11,
            "log:format:",
            0,
            CFSTR("openconnect <%@> DTLS handshake failed: %s (err: %d)"),
            v12,
            v13,
            v9);
          objc_release(v12);
          objc_release(v11);
        }
        -[DLWOpenConnectSocket setDtlsConnected:](self, "setDtlsConnected:", 0);
      }
    }
  }
}
