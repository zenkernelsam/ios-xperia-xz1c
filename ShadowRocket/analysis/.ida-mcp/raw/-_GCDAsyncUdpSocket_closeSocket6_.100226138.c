// -[GCDAsyncUdpSocket closeSocket6] @ 0x100226138
void __cdecl -[GCDAsyncUdpSocket closeSocket6](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *send6Source; // x0
  OS_dispatch_source *receive6Source; // x0
  NSData *cachedLocalAddress6; // x0
  NSString *cachedLocalHost6; // x0

  if ( self->socket6FD != -1 )
  {
    dispatch_source_cancel((dispatch_source_t)self->send6Source);
    dispatch_source_cancel((dispatch_source_t)self->receive6Source);
    -[GCDAsyncUdpSocket resumeSend6Source](self, "resumeSend6Source");
    -[GCDAsyncUdpSocket resumeReceive6Source](self, "resumeReceive6Source");
    send6Source = self->send6Source;
    self->send6Source = 0;
    objc_release(send6Source);
    receive6Source = self->receive6Source;
    self->receive6Source = 0;
    objc_release(receive6Source);
    self->socket6FD = -1;
    self->socket6FDBytesAvailable = 0;
    self->flags &= ~0x2000u;
    cachedLocalAddress6 = self->cachedLocalAddress6;
    self->cachedLocalAddress6 = 0;
    objc_release(cachedLocalAddress6);
    cachedLocalHost6 = self->cachedLocalHost6;
    self->cachedLocalHost6 = 0;
    objc_release(cachedLocalHost6);
    self->cachedLocalPort6 = 0;
  }
}
