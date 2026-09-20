// -[DLWURLChangeDetector isRewriteEnabled] @ 0x100117528
bool __cdecl -[DLWURLChangeDetector isRewriteEnabled](DLWURLChangeDetector *self, SEL a2)
{
  unsigned int state; // w8

  state = self->_state;
  if ( (state & 4) != 0 )
    self->_state = state & 0xFB;
  return (state >> 2) & 1;
}
