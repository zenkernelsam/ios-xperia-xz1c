// -[DLWTUICSession reconnectWithReason:] @ 0x100098f18 size=0xcc
void __cdecl -[DLWTUICSession reconnectWithReason:](DLWTUICSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("tuic session <%@> error => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  if ( (unsigned int)-[DLWTUICSession tries](self, "tries") > 2 )
    -[DLWTUICSession closeWithReason:](self, "closeWithReason:", v4);
  else
    -[DLWTUICSession reconnect](self, "reconnect");
  objc_release(v4);
}