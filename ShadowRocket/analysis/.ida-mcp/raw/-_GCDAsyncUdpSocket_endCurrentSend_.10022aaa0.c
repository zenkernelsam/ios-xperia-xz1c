// -[GCDAsyncUdpSocket endCurrentSend] @ 0x10022aaa0
void __cdecl -[GCDAsyncUdpSocket endCurrentSend](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *sendTimer; // x0
  OS_dispatch_source *v4; // x0
  GCDAsyncUdpSendPacket *currentSend; // x0

  sendTimer = self->sendTimer;
  if ( sendTimer )
  {
    dispatch_source_cancel((dispatch_source_t)sendTimer);
    v4 = self->sendTimer;
    self->sendTimer = 0;
    objc_release(v4);
  }
  currentSend = self->currentSend;
  self->currentSend = 0;
  objc_release(currentSend);
}
