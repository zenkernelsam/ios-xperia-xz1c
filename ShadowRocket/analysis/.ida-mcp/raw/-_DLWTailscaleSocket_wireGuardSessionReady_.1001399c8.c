// -[DLWTailscaleSocket wireGuardSessionReady] @ 0x1001399c8 size=0x18
bool __cdecl -[DLWTailscaleSocket wireGuardSessionReady](DLWTailscaleSocket *self, SEL a2)
{
  tailscale_client *tc; // x0

  tc = self->_tc;
  if ( tc )
    LOBYTE(tc) = tailscale_client_has_wireguard_session(tc, a2);
  return (char)tc;
}