// -[DLWMuxSession increaseConsumed:] @ 0x1000bbda4 size=0xec
void __cdecl -[DLWMuxSession increaseConsumed:](DLWMuxSession *self, SEL a2, unsigned __int64 a3)
{
  unsigned __int64 v4; // x20
  DLWLogger *v5; // x20
  NSString *v6; // x21

  -[DLWMuxSession setConsumed:](self, "setConsumed:", (char *)-[DLWMuxSession consumed](self, "consumed") + a3);
  if ( !-[DLWMuxSession readsPaused](self, "readsPaused") )
  {
    v4 = -[DLWMuxSession consumed](self, "consumed");
    if ( v4 > -[DLWMuxSession window](self, "window") )
    {
      if ( byte_100804E10 == 1 )
      {
        v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("mux session <%@> suspend read"), v6);
        objc_release(v6);
        objc_release(v5);
      }
      -[DLWMuxSession setReadsPaused:](self, "setReadsPaused:", 1);
    }
  }
}