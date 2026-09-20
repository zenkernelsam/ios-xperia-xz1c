// -[GCDAsyncSocketPreBuffer freeIfNeeded] @ 0x1002220cc
void __cdecl -[GCDAsyncSocketPreBuffer freeIfNeeded](GCDAsyncSocketPreBuffer *self, SEL a2)
{
  char *preBuffer; // x0
  char **p_preBuffer; // x19

  p_preBuffer = &self->preBuffer;
  preBuffer = self->preBuffer;
  if ( preBuffer )
  {
    if ( self->writePointer == self->readPointer )
    {
      free(preBuffer);
      *(_OWORD *)p_preBuffer = 0u;
      *((_OWORD *)p_preBuffer + 1) = 0u;
    }
  }
}
