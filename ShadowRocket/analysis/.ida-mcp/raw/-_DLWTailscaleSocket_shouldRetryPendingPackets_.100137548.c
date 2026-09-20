// -[DLWTailscaleSocket shouldRetryPendingPackets] @ 0x100137548
bool __cdecl -[DLWTailscaleSocket shouldRetryPendingPackets](DLWTailscaleSocket *self, SEL a2)
{
  tailscale_client *v2; // x0
  NSMutableArray *v4; // x20
  void *v5; // x21
  tailscale_client *tc; // x0

  if ( self->_routeRefreshRequired )
  {
    LOBYTE(v2) = 0;
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
    v5 = -[NSMutableArray count](v4, "count");
    objc_release(v4);
    if ( !v5 )
      goto LABEL_14;
    if ( self->_hasPendingRawPackets
      && self->_networkConfigured
      && (tc = self->_tc) != 0
      && (unsigned int)tailscale_client_get_state(tc) == 4
      && tailscale_client_get_netmap(self->_tc)
      || -[DLWTailscaleSocket wireGuardSessionReady](self, "wireGuardSessionReady") )
    {
      LOBYTE(v2) = 1;
      return (char)v2;
    }
    if ( !self->_hasPendingTailnetDNS )
    {
LABEL_14:
      LOBYTE(v2) = 0;
      return (char)v2;
    }
    v2 = self->_tc;
    if ( v2 )
      LOBYTE(v2) = tailscale_client_get_netmap(v2) != 0;
  }
  return (char)v2;
}
