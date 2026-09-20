// -[DLWURLChangeDetector isMatchEnabled] @ 0x100117540
bool __cdecl -[DLWURLChangeDetector isMatchEnabled](DLWURLChangeDetector *self, SEL a2)
{
  unsigned int state; // w8

  state = self->_state;
  if ( (state & 8) != 0 )
    self->_state = state & 0xF7;
  return (state >> 3) & 1;
}
