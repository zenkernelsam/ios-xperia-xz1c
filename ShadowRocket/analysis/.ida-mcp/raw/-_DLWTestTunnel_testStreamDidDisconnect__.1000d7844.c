// -[DLWTestTunnel testStreamDidDisconnect:] @ 0x1000d7844 size=0xc8
void __cdecl -[DLWTestTunnel testStreamDidDisconnect:](DLWTestTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w21
  DLWLogger *v6; // x21

  v4 = objc_retain(a3);
  v5 = (unsigned int)objc_msgSend(v4, "sentinel");
  if ( v5 == -[DLWTestTunnel sentinel](self, "sentinel") )
  {
    if ( v4 )
      -[DLWTestTunnel testPingStreamDidDisconnect:](self, "testPingStreamDidDisconnect:", v4);
  }
  else if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v6,
      "log:format:",
      3,
      CFSTR("test server sentinel dismatch %u => %u"),
      objc_msgSend(v4, "sentinel"),
      -[DLWTestTunnel sentinel](self, "sentinel"));
    objc_release(v6);
  }
  objc_release(v4);
}