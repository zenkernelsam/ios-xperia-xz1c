// -[DLWProxyStream relaySocketDidClose:] @ 0x10019aed4
void __cdecl -[DLWProxyStream relaySocketDidClose:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x20
  DLWLogger *v5; // x21
  NSNumber *v6; // x22
  void *v7; // x23
  NSMutableDictionary *v8; // x21
  void *v9; // x22

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "socketId"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("proxy stream <%@> socks5 relay did close => %@"), v6, v7);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  objc_msgSend(v4, "setDelegate:", 0);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream relaySockets](self, "relaySockets"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "socketId"));
  -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v9);
  objc_release(v9);
  objc_release(v8);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFF7FFFF);
  -[DLWProxyStream close](self, "close");
  objc_release(v4);
}
