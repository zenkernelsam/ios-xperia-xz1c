// -[DLWWSBackend websocketClose] @ 0x1000aab38 size=0xdc
bool __cdecl -[DLWWSBackend websocketClose](DLWWSBackend *self, SEL a2)
{
  _BOOL4 v3; // w0
  DLWLogger *v4; // x20
  DLWServer *v5; // x21
  NSString *v6; // x22

  v3 = -[DLWWSBackend headerReceived](self, "headerReceived");
  if ( v3 )
  {
    if ( -[DLWWSBackend closed](self, "closed") )
    {
      LOBYTE(v3) = 0;
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v6 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v5, "uuid"));
        -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("backend websocket <%@> send close"), v6);
        objc_release(v6);
        objc_release(v5);
        objc_release(v4);
      }
      -[DLWWSBackend websocketWriteMessageType:code:](self, "websocketWriteMessageType:code:", 8, 1000);
      LOBYTE(v3) = 1;
    }
  }
  return v3;
}