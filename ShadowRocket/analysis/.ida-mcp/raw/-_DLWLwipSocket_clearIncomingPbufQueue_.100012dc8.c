// -[DLWLwipSocket clearIncomingPbufQueue] @ 0x100012dc8 size=0x44
void __cdecl -[DLWLwipSocket clearIncomingPbufQueue](DLWLwipSocket *self, SEL a2)
{
  pbuf *i; // x0

  for ( i = self->incomingPbufHead; i; i = self->incomingPbufHead )
  {
    self->incomingPbufHead = i->var0;
    i->var0 = 0;
    pbuf_free();
  }
  *(_OWORD *)&self->incomingPbufTail = 0u;
  *(_OWORD *)&self->incomingBytesAvailable = 0u;
}