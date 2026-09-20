// -[DLWV2raySession mkcpConnectionDidDisconnect:withError:] @ 0x100142fec size=0xcc
void __cdecl -[DLWV2raySession mkcpConnectionDidDisconnect:withError:](DLWV2raySession *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  DLWLogger *v6; // x21
  NSString *v7; // x22
  DLWMuxSessionDelegate *v8; // x21

  v5 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("v2ray session <%@> mkcp did disconnect"), v7);
    objc_release(v7);
    objc_release(v6);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v8, "muxSessionDidDisconnect:withError:", self, v5);
  objc_release(v8);
  objc_release(v5);
}