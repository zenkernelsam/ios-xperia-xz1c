// -[DLWDNSTunnel recreateAllSockets] @ 0x1000db658 size=0x8c
void __cdecl -[DLWDNSTunnel recreateAllSockets](DLWDNSTunnel *self, SEL a2)
{
  DLWLogger *v3; // x20
  DLWSentinel *v4; // x20

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("dns tunnel recreate all sockets"));
    objc_release(v3);
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel sentinel](self, "sentinel"));
  -[DLWSentinel increase](v4, "increase");
  objc_release(v4);
  -[DLWDNSTunnel removeAllSockets](self, "removeAllSockets");
  -[DLWDNSTunnel createAllSockets](self, "createAllSockets");
}