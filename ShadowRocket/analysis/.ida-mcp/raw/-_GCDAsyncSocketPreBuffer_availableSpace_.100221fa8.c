// -[GCDAsyncSocketPreBuffer availableSpace] @ 0x100221fa8
unsigned __int64 __cdecl -[GCDAsyncSocketPreBuffer availableSpace](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  char *preBuffer; // x8

  preBuffer = self->preBuffer;
  if ( preBuffer )
    return &preBuffer[self->preBufferSize] - self->writePointer;
  else
    return 0;
}
