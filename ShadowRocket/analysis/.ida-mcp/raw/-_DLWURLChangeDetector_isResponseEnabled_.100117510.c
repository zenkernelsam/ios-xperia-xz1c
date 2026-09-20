// -[DLWURLChangeDetector isResponseEnabled] @ 0x100117510
bool __cdecl -[DLWURLChangeDetector isResponseEnabled](DLWURLChangeDetector *self, SEL a2)
{
  unsigned int state; // w8

  state = self->_state;
  if ( (state & 2) != 0 )
    self->_state = state & 0xFD;
  return (state >> 1) & 1;
}
