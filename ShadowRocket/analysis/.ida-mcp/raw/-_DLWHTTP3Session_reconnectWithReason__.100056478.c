// -[DLWHTTP3Session reconnectWithReason:] @ 0x100056478 size=0xd4
void __cdecl -[DLWHTTP3Session reconnectWithReason:](DLWHTTP3Session *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("http3 <%@> error => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  if ( -[DLWHTTP3Session tries](self, "tries") > 1 )
    -[DLWHTTPSession closeWithReason:](self, "closeWithReason:", CFSTR("%@"), v4);
  else
    -[DLWHTTP3Session reconnect](self, "reconnect");
  objc_release(v4);
}