// -[DLWXHTTP3Socket reconnectWithReason:] @ 0x1001c5e28
void __cdecl -[DLWXHTTP3Socket reconnectWithReason:](DLWXHTTP3Socket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("xhttp h3 <%@> error => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  if ( -[DLWXHTTP3Socket tries](self, "tries") > 1 )
    -[DLWXHTTPSocket closeWithReason:](self, "closeWithReason:", CFSTR("%@"), v4);
  else
    -[DLWXHTTP3Socket reconnect](self, "reconnect");
  objc_release(v4);
}
