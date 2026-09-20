// -[DLWLowSocket shouldInputLocalTCPPacketToLwip:] @ 0x100024c84 size=0x10
bool __cdecl -[DLWLowSocket shouldInputLocalTCPPacketToLwip:](DLWLowSocket *self, SEL a2, id a3)
{
  return self->_lwipContext != 0;
}