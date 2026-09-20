// -[DLWMuxSession prepareInvalidate] @ 0x1000bc68c size=0x20
bool __cdecl -[DLWMuxSession prepareInvalidate](DLWMuxSession *self, SEL a2)
{
  bool *p_invalidated; // x8
  unsigned __int8 v3; // w9

  p_invalidated = &self->_invalidated;
  do
    v3 = __ldaxr((unsigned __int8 *)p_invalidated);
  while ( __stlxr(1u, (unsigned __int8 *)p_invalidated) );
  return (v3 & 1) == 0;
}