// -[DLWTailscaleSocket ensureExitNodeTunnel] @ 0x100139b58 size=0x18c
bool __cdecl -[DLWTailscaleSocket ensureExitNodeTunnel](DLWTailscaleSocket *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x21
  __int64 exit_node_peer; // x21
  tailscale_client *tc; // x22
  __int64 v7; // x23
  __int64 v8; // x0
  NSString *v9; // x21
  DLWLogger *v10; // x22
  bool v11; // w20

  if ( self->_tc )
  {
    v3 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket resolvedExitNodeStableID](self, "resolvedExitNodeStableID"));
    if ( !-[NSString length](v3, "length") )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
      objc_release(v3);
      v3 = v4;
    }
    if ( -[NSString length](v3, "length") )
      tailscale_client_select_exit_node(self->_tc, -[NSString UTF8String](objc_retainAutorelease(v3), "UTF8String"), 1);
    exit_node_peer = tailscale_client_get_exit_node_peer(self->_tc);
    -[DLWTailscaleSocket updateExitNodeRoutingReady](self, "updateExitNodeRoutingReady");
    if ( exit_node_peer )
    {
      if ( (tailscale_client_has_peer_tunnel(self->_tc, exit_node_peer + 8) & 1) != 0 )
      {
LABEL_12:
        v11 = 1;
LABEL_15:
        objc_release(v3);
        return v11;
      }
      tc = self->_tc;
      v7 = -[DLWTailscaleSocket keepaliveInterval](self, "keepaliveInterval");
      v8 = arc4random();
      if ( (unsigned int)tailscale_client_install_exit_node_tunnel(tc, v7, v8) )
      {
        v9 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", exit_node_peer + 8));
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v10, "log:format:", 2, CFSTR("tailscale: installed exit node tunnel for %@"), v9);
          objc_release(v10);
        }
        -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
        objc_release(v9);
        goto LABEL_12;
      }
    }
    v11 = 0;
    goto LABEL_15;
  }
  return 0;
}