// -[DLWMuxSession prepareDisconnect] @ 0x1000bc6ac size=0x20
bool __cdecl -[DLWMuxSession prepareDisconnect](DLWMuxSession *self, SEL a2)
{
  bool *p_disconnecting; // x8
  unsigned __int8 v3; // w9

  p_disconnecting = &self->_disconnecting;
  do
    v3 = __ldaxr((unsigned __int8 *)p_disconnecting);
  while ( __stlxr(1u, (unsigned __int8 *)p_disconnecting) );
  return (v3 & 1) == 0;
}