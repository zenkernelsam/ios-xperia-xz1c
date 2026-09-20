// -[DLWTailscaleSocket appendPendingRawPacket:] @ 0x10013718c
void __cdecl -[DLWTailscaleSocket appendPendingRawPacket:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableArray *v5; // x21
  void *v6; // x22

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    self->_hasPendingRawPackets = 1;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
    v6 = objc_msgSend(v4, "mutableCopy");
    -[NSMutableArray addObject:](v5, "addObject:", v6);
    objc_release(v6);
    objc_release(v5);
    if ( self->_tc && self->_preferredDERP )
      tailscale_client_connect_derp_region();
    -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
  }
  objc_release(v4);
}
