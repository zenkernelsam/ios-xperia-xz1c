// -[DLWHTTP3Session reconnect] @ 0x1000563bc size=0xbc
void __cdecl -[DLWHTTP3Session reconnect](DLWHTTP3Session *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      3,
      CFSTR("http3 <%@> reconnect tries <%d>"),
      v4,
      -[DLWHTTP3Session tries](self, "tries"));
    objc_release(v4);
    objc_release(v3);
  }
  -[DLWHTTP3Session setTries:](self, "setTries:", (unsigned int)-[DLWHTTP3Session tries](self, "tries") + 1);
  -[DLWHTTP3Session cleanup](self, "cleanup");
  -[DLWHTTP3Session start](self, "start");
}