// -[GCDAsyncSocketPreBuffer availableBytes] @ 0x100221f04
unsigned __int64 __cdecl -[GCDAsyncSocketPreBuffer availableBytes](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  if ( self->preBuffer )
    return self->writePointer - self->readPointer;
  else
    return 0;
}
