// -[DLWTcpStream mitmSession:didCloseWithError:] @ 0x10018598c size=0xb0
void __cdecl -[DLWTcpStream mitmSession:didCloseWithError:](DLWTcpStream *self, SEL a2, id a3, id a4)
{
  id v5; // x21
  DLWLogger *v6; // x20
  NSNumber *v7; // x22

  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retain(a4);
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("tcp stream <%@> http2 session closed with error: %@"), v7, v5);
    objc_release(v5);
    objc_release(v7);
    objc_release(v6);
  }
  -[DLWTcpStream close](self, "close");
}