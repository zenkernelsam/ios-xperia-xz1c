// -[DLWTailscaleSocket hasExitNodeRouting] @ 0x10012dae8
bool __cdecl -[DLWTailscaleSocket hasExitNodeRouting](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int8 v2; // w8

  v2 = atomic_load((unsigned __int8 *)&self->_exitNodeRoutingReady);
  return v2 & 1;
}
