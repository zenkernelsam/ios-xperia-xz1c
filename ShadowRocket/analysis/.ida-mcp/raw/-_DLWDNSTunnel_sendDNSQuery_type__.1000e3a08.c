// -[DLWDNSTunnel sendDNSQuery:type:] @ 0x1000e3a08 size=0xb0
void __cdecl -[DLWDNSTunnel sendDNSQuery:type:](DLWDNSTunnel *self, SEL a2, id a3, unsigned __int64 a4)
{
  id v6; // x0
  void *v7; // x19
  unsigned int v8; // w0
  NSMutableSet *v9; // x21
  void *v10; // x22

  v6 = objc_retain(a3);
  v7 = v6;
  if ( a4 == 3 )
    objc_msgSend(v6, "setFallback:", 1);
  -[DLWDNSTunnel writeDNSQuery:type:](self, "writeDNSQuery:type:", v7, a4);
  v8 = (unsigned int)objc_msgSend(v7, "count");
  if ( a4 != 3 && !v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](self, "fallbackServers"));
    v10 = -[NSMutableSet count](v9, "count");
    objc_release(v9);
    if ( v10 )
      -[DLWDNSTunnel sendDNSQuery:type:](self, "sendDNSQuery:type:", v7, 3);
  }
  objc_msgSend(v7, "clear");
  objc_release(v7);
}