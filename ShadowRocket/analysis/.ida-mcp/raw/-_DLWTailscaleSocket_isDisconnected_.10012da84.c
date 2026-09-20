// -[DLWTailscaleSocket isDisconnected] @ 0x10012da84
bool __cdecl -[DLWTailscaleSocket isDisconnected](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int8 v2; // w8

  v2 = atomic_load((unsigned __int8 *)&self->_sessionActive);
  return (v2 & 1) == 0;
}
