// -[DLWTailscaleSocket ensureTunnelForDestination:isV6:] @ 0x100139a08 size=0x150
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWTailscaleSocket ensureTunnelForDestination:isV6:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        bool a4)
{
  DLWTailscaleSocket *v4; // x19
  _BOOL8 v5; // x20
  __int64 peer_for_destination; // x0
  __int64 v8; // x22
  tailscale_client *tc; // x23
  void *v10; // x24
  __int64 v11; // x0
  NSString *v12; // x20
  DLWLogger *v13; // x21

  v4 = self;
  LOBYTE(self) = 0;
  if ( a3 && v4->_tc )
  {
    v5 = a4;
    peer_for_destination = tailscale_client_find_peer_for_destination(v4->_tc, a3, a4);
    if ( peer_for_destination )
    {
      v8 = peer_for_destination;
      if ( (tailscale_client_has_peer_tunnel(v4->_tc, peer_for_destination + 8) & 1) != 0 )
      {
LABEL_9:
        LOBYTE(self) = 1;
        return (char)self;
      }
      tc = v4->_tc;
      v10 = (void *)-[DLWTailscaleSocket keepaliveInterval](v4, "keepaliveInterval");
      v11 = arc4random();
      LODWORD(self) = tailscale_client_install_destination_tunnel(tc, a3, v5, v10, v11);
      if ( (_DWORD)self )
      {
        v12 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v8 + 8));
        if ( byte_100804E10 == 1 )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v13, "log:format:", 2, CFSTR("tailscale: installed destination tunnel for %@"), v12);
          objc_release(v13);
        }
        -[DLWTailscaleSocket requestFastTick](v4, "requestFastTick");
        objc_release(v12);
        goto LABEL_9;
      }
    }
    else
    {
      LODWORD(self) = -[DLWTailscaleSocket hasExitNodeRouting](v4, "hasExitNodeRouting");
      if ( (_DWORD)self )
        LOBYTE(self) = -[DLWTailscaleSocket ensureExitNodeTunnel](v4, "ensureExitNodeTunnel");
    }
  }
  return (char)self;
}