// -[DLWURLChangeDetector isRequestEnabled] @ 0x1001174f8
bool __cdecl -[DLWURLChangeDetector isRequestEnabled](DLWURLChangeDetector *self, SEL a2)
{
  unsigned __int8 state; // w8

  state = self->_state;
  if ( (state & 1) != 0 )
    self->_state = state & 0xFE;
  return state & 1;
}
