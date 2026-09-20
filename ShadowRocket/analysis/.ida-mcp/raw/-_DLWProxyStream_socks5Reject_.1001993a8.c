// -[DLWProxyStream socks5Reject] @ 0x1001993a8
void __cdecl -[DLWProxyStream socks5Reject](DLWProxyStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSNumber *v4; // x21
  NSString *v5; // x22
  DLWNetworkUsage *v6; // x20

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> socks5 stream proxy stream reject host %@:%hu"),
      v4,
      v5,
      -[DLWScriptStream port](self, "port"));
    objc_release(v5);
    objc_release(v4);
    objc_release(v3);
  }
  v6 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage reject](v6, "reject");
  objc_release(v6);
  -[DLWProxyStream socks5ResponseConnectWithStatus:tag:](self, "socks5ResponseConnectWithStatus:tag:", 2, -18);
}
