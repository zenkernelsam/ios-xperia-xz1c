// -[DLWMuxSession suspendIdleTimer] @ 0x1000bc108 size=0x10c
void __cdecl -[DLWMuxSession suspendIdleTimer](DLWMuxSession *self, SEL a2)
{
  NSMutableIndexSet *v3; // x20
  void *v4; // x21
  DLWDispatchTimer *v5; // x20
  DLWDispatchTimer *v6; // x20
  DLWLogger *v7; // x20
  NSString *v8; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v4 = -[NSMutableIndexSet count](v3, "count");
  objc_release(v3);
  if ( !v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession idleTimer](self, "idleTimer"));
    objc_release(v5);
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession idleTimer](self, "idleTimer"));
      -[DLWDispatchTimer startAtForever](v6, "startAtForever");
      objc_release(v6);
      if ( byte_100804E10 == 1 )
      {
        v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("mux session <%@> suspend idle timer"), v8);
        objc_release(v8);
        objc_release(v7);
      }
    }
    -[DLWMuxSession markSessionActive](self, "markSessionActive");
  }
}