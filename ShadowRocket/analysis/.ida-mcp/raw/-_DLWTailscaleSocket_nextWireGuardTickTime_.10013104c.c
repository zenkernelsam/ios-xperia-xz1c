// -[DLWTailscaleSocket nextWireGuardTickTime] @ 0x10013104c
unsigned __int64 __cdecl -[DLWTailscaleSocket nextWireGuardTickTime](DLWTailscaleSocket *self, SEL a2)
{
  tailscale_client *tc; // x0

  tc = self->_tc;
  if ( tc )
    return tailscale_client_next_tick_time_ns(tc, a2);
  else
    return -1;
}
