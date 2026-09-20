// -[DLWMuxSession ackWithConsumed:] @ 0x1000bbe90 size=0x104
void __cdecl -[DLWMuxSession ackWithConsumed:](DLWMuxSession *self, SEL a2, unsigned __int64 a3)
{
  char *v5; // x2
  unsigned __int64 v6; // x20
  DLWLogger *v7; // x20
  NSString *v8; // x21

  if ( -[DLWMuxSession consumed](self, "consumed") >= a3 )
    v5 = (char *)-[DLWMuxSession consumed](self, "consumed") - a3;
  else
    v5 = 0;
  -[DLWMuxSession setConsumed:](self, "setConsumed:", v5);
  if ( -[DLWMuxSession readsPaused](self, "readsPaused") )
  {
    v6 = -[DLWMuxSession consumed](self, "consumed");
    if ( -[DLWMuxSession window](self, "window") > 4 * v6 )
    {
      if ( byte_100804E10 == 1 )
      {
        v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("mux session <%@> resume read"), v8);
        objc_release(v8);
        objc_release(v7);
      }
      -[DLWMuxSession setReadsPaused:](self, "setReadsPaused:", 0);
    }
  }
}