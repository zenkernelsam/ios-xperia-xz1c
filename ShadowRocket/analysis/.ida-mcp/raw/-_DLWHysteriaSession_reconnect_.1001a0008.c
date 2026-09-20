// -[DLWHysteriaSession reconnect] @ 0x1001a0008 size=0xc0
void __cdecl -[DLWHysteriaSession reconnect](DLWHysteriaSession *self, SEL a2)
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
      CFSTR("hysteria session <%@> reconnect tries <%d>"),
      v4,
      -[DLWHysteriaSession tries](self, "tries"));
    objc_release(v4);
    objc_release(v3);
  }
  -[DLWHysteriaSession setTries:](self, "setTries:", (unsigned __int8)(-[DLWHysteriaSession tries](self, "tries") + 1));
  -[DLWHysteriaSession cleanup](self, "cleanup");
  -[DLWHysteriaSession start](self, "start");
}