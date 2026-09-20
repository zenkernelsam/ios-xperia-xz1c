// -[DLWMuxSession performInvalidate] @ 0x1000bc6cc size=0xe8
void __cdecl -[DLWMuxSession performInvalidate](DLWMuxSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWDispatchTimer *v4; // x20
  DLWLogger *v5; // x20
  NSString *v6; // x19

  -[DLWMuxSession setDelegate:](self, "setDelegate:", 0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession idleTimer](self, "idleTimer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession idleTimer](self, "idleTimer"));
    -[DLWDispatchTimer stop](v4, "stop");
    objc_release(v4);
    -[DLWMuxSession setIdleTimer:](self, "setIdleTimer:", 0);
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("mux session <%@> stop idle timer"), v6);
      objc_release(v6);
      objc_release(v5);
    }
  }
}