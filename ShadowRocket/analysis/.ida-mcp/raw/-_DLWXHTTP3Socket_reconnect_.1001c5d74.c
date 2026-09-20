// -[DLWXHTTP3Socket reconnect] @ 0x1001c5d74
void __cdecl -[DLWXHTTP3Socket reconnect](DLWXHTTP3Socket *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      3,
      CFSTR("xhttp h3 <%@> reconnect tries <%d>"),
      v4,
      -[DLWXHTTP3Socket tries](self, "tries"));
    objc_release(v4);
    objc_release(v3);
  }
  -[DLWXHTTP3Socket setTries:](self, "setTries:", (unsigned int)-[DLWXHTTP3Socket tries](self, "tries") + 1);
  -[DLWXHTTP3Socket start](self, "start");
}
