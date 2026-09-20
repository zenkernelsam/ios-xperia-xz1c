// -[DLWTailscaleSocket sendDNSQuery:] @ 0x10013742c
void __cdecl -[DLWTailscaleSocket sendDNSQuery:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  tailscale_client *tc; // x0
  NSMutableArray *v6; // x21
  objc_super v7; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  -[DLWTailscaleSocket noteDemandTunnelTrafficActivity](self, "noteDemandTunnelTrafficActivity");
  objc_msgSend(v4, "setSupportsIPv4:", -[DLWLowSocket supportsIPv4](self, "supportsIPv4"));
  objc_msgSend(v4, "setSupportsIPv6:", -[DLWLowSocket supportsIPv6](self, "supportsIPv6"));
  if ( self->_routeRefreshRequired )
  {
    -[DLWTailscaleSocket appendOnDemandRequest:](self, "appendOnDemandRequest:", v4);
  }
  else
  {
    tc = self->_tc;
    if ( tc && tailscale_client_get_netmap(tc) )
    {
      if ( !-[DLWTailscaleSocket resolveTailnetDNSQuery:](self, "resolveTailnetDNSQuery:", v4) )
      {
        v7.receiver = self;
        v7.super_class = (Class)&OBJC_CLASS___DLWTailscaleSocket;
        -[DLWLowSocket sendDNSQuery:](&v7, "sendDNSQuery:", v4);
      }
    }
    else
    {
      self->_hasPendingTailnetDNS = 1;
      v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
      -[NSMutableArray addObject:](v6, "addObject:", v4);
      objc_release(v6);
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    }
  }
  objc_release(v4);
}
