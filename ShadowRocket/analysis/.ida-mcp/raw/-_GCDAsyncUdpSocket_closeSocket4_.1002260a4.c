// -[GCDAsyncUdpSocket closeSocket4] @ 0x1002260a4
void __cdecl -[GCDAsyncUdpSocket closeSocket4](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *send4Source; // x0
  OS_dispatch_source *receive4Source; // x0
  NSData *cachedLocalAddress4; // x0
  NSString *cachedLocalHost4; // x0

  if ( self->socket4FD != -1 )
  {
    dispatch_source_cancel((dispatch_source_t)self->send4Source);
    dispatch_source_cancel((dispatch_source_t)self->receive4Source);
    -[GCDAsyncUdpSocket resumeSend4Source](self, "resumeSend4Source");
    -[GCDAsyncUdpSocket resumeReceive4Source](self, "resumeReceive4Source");
    send4Source = self->send4Source;
    self->send4Source = 0;
    objc_release(send4Source);
    receive4Source = self->receive4Source;
    self->receive4Source = 0;
    objc_release(receive4Source);
    self->socket4FD = -1;
    self->socket4FDBytesAvailable = 0;
    self->flags &= ~0x1000u;
    cachedLocalAddress4 = self->cachedLocalAddress4;
    self->cachedLocalAddress4 = 0;
    objc_release(cachedLocalAddress4);
    cachedLocalHost4 = self->cachedLocalHost4;
    self->cachedLocalHost4 = 0;
    objc_release(cachedLocalHost4);
    self->cachedLocalPort4 = 0;
  }
}
