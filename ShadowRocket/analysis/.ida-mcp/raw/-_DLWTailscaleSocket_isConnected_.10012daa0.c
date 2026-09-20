// -[DLWTailscaleSocket isConnected] @ 0x10012daa0
bool __cdecl -[DLWTailscaleSocket isConnected](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int8 v2; // w8

  v2 = atomic_load((unsigned __int8 *)&self->_tailscaleRunning);
  return v2 & 1;
}
