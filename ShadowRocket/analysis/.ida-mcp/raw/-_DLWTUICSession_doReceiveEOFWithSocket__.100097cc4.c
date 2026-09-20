// -[DLWTUICSession doReceiveEOFWithSocket:] @ 0x100097cc4 size=0xf4
void __cdecl -[DLWTUICSession doReceiveEOFWithSocket:](DLWTUICSession *self, SEL a2, id a3)
{
  DLWDispatchUDPSocket *v4; // x20
  DLWDispatchUDPSocket *v5; // x21
  DLWLogger *v6; // x20
  NSString *v7; // x21

  v4 = (DLWDispatchUDPSocket *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession preSocket](self, "preSocket"));
  objc_release(v4);
  objc_release(v5);
  if ( v5 == v4 )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("tuic session <%@> close previous socket"), v7);
      objc_release(v7);
      objc_release(v6);
    }
    -[DLWTUICSession setPreSocket:](self, "setPreSocket:", 0);
  }
  else
  {
    -[DLWTUICSession reconnectWithReason:](self, "reconnectWithReason:", CFSTR("receive eof"));
  }
}