// -[DLWTailscaleSocket isReadyForLwipRouting] @ 0x10012dab8
bool __cdecl -[DLWTailscaleSocket isReadyForLwipRouting](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int8 v2; // w8

  v2 = atomic_load((unsigned __int8 *)&self->_lwipRoutingReady);
  return v2 & 1;
}
