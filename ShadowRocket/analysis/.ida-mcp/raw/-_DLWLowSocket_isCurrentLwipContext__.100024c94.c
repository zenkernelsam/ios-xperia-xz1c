// -[DLWLowSocket isCurrentLwipContext:] @ 0x100024c94 size=0x10
bool __cdecl -[DLWLowSocket isCurrentLwipContext:](DLWLowSocket *self, SEL a2, id a3)
{
  return self->_lwipContext == a3;
}