// -[DLWTUICSession sendHeartbeat] @ 0x10009a630 size=0x118
bool __cdecl -[DLWTUICSession sendHeartbeat](DLWTUICSession *self, SEL a2)
{
  ngtcp2_conn *conn; // x0
  __int64 v4; // x0
  __int64 v5; // x20
  DLWLogger *v6; // x21
  NSString *v7; // x19
  _BYTE v9[2]; // [xsp+16h] [xbp-2Ah] BYREF
  __int64 v10; // [xsp+18h] [xbp-28h] BYREF

  conn = self->conn;
  if ( conn )
  {
    v10 = -1;
    v4 = ngtcp2_conn_open_uni_stream(conn, &v10, 0);
    if ( (_DWORD)v4 )
    {
      if ( byte_100804E10 == 1 )
      {
        v5 = v4;
        v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v6,
          "log:format:",
          0,
          CFSTR("tuic session <%@> ngtcp2_conn_open_uni_stream => %s"),
          v7,
          ngtcp2_strerror(v5));
        objc_release(v7);
        objc_release(v6);
      }
      LOBYTE(conn) = 0;
    }
    else
    {
      -[DLWTUICSession setHeartbeats:](self, "setHeartbeats:", -[DLWTUICSession heartbeats](self, "heartbeats") + 1);
      v9[0] = -[DLWTUICSession version](self, "version");
      v9[1] = 4;
      LOBYTE(conn) = -[DLWTUICSession sendBytes:length:streamId:flags:](
                       self,
                       "sendBytes:length:streamId:flags:",
                       v9,
                       2,
                       v10,
                       0x80000000LL) > 0;
    }
  }
  return (char)conn;
}