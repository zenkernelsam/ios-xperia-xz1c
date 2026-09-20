// -[DLWLowSocket hasActiveLwipSockets] @ 0x100024c64 size=0x20
bool __cdecl -[DLWLowSocket hasActiveLwipSockets](DLWLowSocket *self, SEL a2)
{
  return -[DLWLwipContext activeSocketCount](self->_lwipContext, "activeSocketCount") != 0;
}