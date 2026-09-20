// -[DLWMieruSession updateWaitingForFIN] @ 0x1000a0298 size=0x18
void __cdecl -[DLWMieruSession updateWaitingForFIN](DLWMieruSession *self, SEL a2)
{
  -[DLWMuxSession setWaitingForFIN:](self, "setWaitingForFIN:", self->_closingStreamCount != 0);
}