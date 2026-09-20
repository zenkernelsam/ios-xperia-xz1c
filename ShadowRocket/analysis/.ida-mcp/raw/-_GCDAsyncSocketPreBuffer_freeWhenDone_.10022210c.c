// -[GCDAsyncSocketPreBuffer freeWhenDone] @ 0x10022210c
bool __cdecl -[GCDAsyncSocketPreBuffer freeWhenDone](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  char *preBuffer; // x8

  preBuffer = self->preBuffer;
  return preBuffer && preBuffer == self->readPointer;
}
