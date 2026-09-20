// -[DLWQuicSocket endCurrentRead] @ 0x100044720
void __cdecl -[DLWQuicSocket endCurrentRead](DLWQuicSocket *self, SEL a2)
{
  OS_dispatch_source *readTimer; // x0
  OS_dispatch_source *v4; // x0
  GCDAsyncReadPacket *currentRead; // x0

  readTimer = self->readTimer;
  if ( readTimer )
  {
    dispatch_source_cancel((dispatch_source_t)readTimer);
    v4 = self->readTimer;
    self->readTimer = 0;
    objc_release(v4);
  }
  currentRead = self->currentRead;
  self->currentRead = 0;
  objc_release(currentRead);
}
