// -[DLWServer isChainMissing] @ 0x100061bc0
bool __cdecl -[DLWServer isChainMissing](DLWServer *self, SEL a2)
{
  return (*((_BYTE *)&self->support + 4) & 0xC) == 4 && self->_forward == 0;
}
