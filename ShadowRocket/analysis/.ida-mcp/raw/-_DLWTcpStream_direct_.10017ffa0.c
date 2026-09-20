// -[DLWTcpStream direct] @ 0x10017ffa0
void __cdecl -[DLWTcpStream direct](DLWTcpStream *self, SEL a2)
{
  id v3; // x19
  DLWLogger *v4; // x21
  NSNumber *v5; // x22
  DLWNetworkUsage *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream finalHost](self, "finalHost"));
  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v4,
      "log:format:",
      3,
      CFSTR("tcp stream <%@> tcp direct => %@:%hu"),
      v5,
      v3,
      -[DLWScriptStream port](self, "port"));
    objc_release(v5);
    objc_release(v4);
  }
  if ( v3 )
  {
    -[DLWScriptStream lookupHost:port:](self, "lookupHost:port:", v3, -[DLWScriptStream port](self, "port"));
    v6 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage direct](v6, "direct");
    objc_release(v6);
  }
  else
  {
    -[DLWTcpStream close](self, "close");
  }
  objc_release(v3);
}
