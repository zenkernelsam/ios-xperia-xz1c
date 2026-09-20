// -[DLWTcpTunnel tcpMatchTimerDidFireForUUID:] @ 0x1000ba364 size=0x78
void __cdecl -[DLWTcpTunnel tcpMatchTimerDidFireForUUID:](DLWTcpTunnel *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableDictionary *v5; // x21
  void *v6; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel streams](self, "streams"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v4);
  objc_release(v5);
  if ( v6 )
    objc_msgSend(v6, "tcpMatchTimerDidFire");
  objc_release(v6);
}