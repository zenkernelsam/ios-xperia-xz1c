// -[DLWTUICSession sendDissociate:] @ 0x10009a748 size=0x15c
bool __cdecl -[DLWTUICSession sendDissociate:](DLWTUICSession *self, SEL a2, unsigned int a3)
{
  ngtcp2_conn *conn; // x0
  __int64 v6; // x0
  __int64 v7; // x21
  DLWLogger *v8; // x20
  NSString *v9; // x19
  bool v10; // w19
  __int64 v11; // x3
  NSData *v12; // x20
  __int16 v14; // [xsp+12h] [xbp-2Eh] BYREF
  unsigned int v15; // [xsp+14h] [xbp-2Ch]
  __int64 v16; // [xsp+18h] [xbp-28h] BYREF

  conn = self->conn;
  if ( !conn )
    return 0;
  v16 = -1;
  v6 = ngtcp2_conn_open_uni_stream(conn, &v16, 0);
  if ( (_DWORD)v6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = v6;
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        0,
        CFSTR("tuic session <%@> ngtcp2_conn_open_uni_stream => %s"),
        v9,
        ngtcp2_strerror(v7));
      objc_release(v9);
      objc_release(v8);
    }
    return 0;
  }
  if ( -[DLWTUICSession version](self, "version") == 5 || !-[DLWTUICSession version](self, "version") )
  {
    v14 = 773;
    LOWORD(v15) = a3;
    v11 = 4;
  }
  else
  {
    v14 = 772;
    v15 = a3;
    v11 = 6;
  }
  v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v14, v11));
  v10 = -[DLWTUICSession sendFinWithData:streamId:](self, "sendFinWithData:streamId:", v12, v16);
  objc_release(v12);
  return v10;
}