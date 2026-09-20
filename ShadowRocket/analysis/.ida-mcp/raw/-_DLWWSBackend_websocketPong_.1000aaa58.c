// -[DLWWSBackend websocketPong] @ 0x1000aaa58 size=0xe0
void __cdecl -[DLWWSBackend websocketPong](DLWWSBackend *self, SEL a2)
{
  DLWLogger *v3; // x20
  DLWServer *v4; // x21
  NSString *v5; // x22

  if ( -[DLWWSBackend headerReceived](self, "headerReceived") && !-[DLWWSBackend closed](self, "closed") )
  {
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v4, "uuid"));
      -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("backend websocket <%@> send pong"), v5);
      objc_release(v5);
      objc_release(v4);
      objc_release(v3);
    }
    -[DLWWSBackend websocketWriteMessageType:code:](self, "websocketWriteMessageType:code:", 10, 0);
  }
}