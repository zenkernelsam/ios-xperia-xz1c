// -[DLWTUICSession reconnect] @ 0x100098e60 size=0xb8
void __cdecl -[DLWTUICSession reconnect](DLWTUICSession *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("tuic session <%@> reconnect"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  -[DLWTUICSession setTries:](self, "setTries:", (unsigned __int8)(-[DLWTUICSession tries](self, "tries") + 1));
  -[DLWTUICSession cleanup](self, "cleanup");
  -[DLWTUICSession start](self, "start");
}