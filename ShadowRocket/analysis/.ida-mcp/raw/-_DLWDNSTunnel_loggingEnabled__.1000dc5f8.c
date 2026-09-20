// -[DLWDNSTunnel loggingEnabled:] @ 0x1000dc5f8 size=0xd4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSTunnel loggingEnabled:](DLWDNSTunnel *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x19
  DLWLogger *v5; // x21
  id v6; // x21

  v3 = a3;
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("dns tunnel logging enable => %d"), v3);
    objc_release(v5);
  }
  if ( v3 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLoggingManager dnsManager](&OBJC_CLASS___DLWLoggingManager, "dnsManager"));
    objc_msgSend(v6, "open");
LABEL_7:
    objc_release(v6);
    goto LABEL_8;
  }
  if ( -[DLWDNSTunnel verbose](self, "verbose") )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLoggingManager dnsManager](&OBJC_CLASS___DLWLoggingManager, "dnsManager"));
    objc_msgSend(v6, "close");
    goto LABEL_7;
  }
LABEL_8:
  -[DLWDNSTunnel setVerbose:](self, "setVerbose:", v3);
}