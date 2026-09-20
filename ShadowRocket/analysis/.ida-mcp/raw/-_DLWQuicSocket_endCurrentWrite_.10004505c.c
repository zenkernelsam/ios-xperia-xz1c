// -[DLWQuicSocket endCurrentWrite] @ 0x10004505c
void __cdecl -[DLWQuicSocket endCurrentWrite](DLWQuicSocket *self, SEL a2)
{
  OS_dispatch_source *writeTimer; // x0
  OS_dispatch_source *v4; // x0
  GCDAsyncWritePacket *currentWrite; // x0

  writeTimer = self->writeTimer;
  if ( writeTimer )
  {
    dispatch_source_cancel((dispatch_source_t)writeTimer);
    v4 = self->writeTimer;
    self->writeTimer = 0;
    objc_release(v4);
  }
  currentWrite = self->currentWrite;
  self->currentWrite = 0;
  objc_release(currentWrite);
}
