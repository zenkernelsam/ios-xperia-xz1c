// -[DLWTailscaleSocket wireGuardSessionReadyForDestination:isV6:] @ 0x1001399e0 size=0x28
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWTailscaleSocket wireGuardSessionReadyForDestination:isV6:](
        DLWTailscaleSocket *self,
        SEL a2,
        const char *a3,
        bool a4)
{
  tailscale_client *tc; // x0

  return a3 && (tc = self->_tc) != 0 && tailscale_client_kick_destination_session(tc, a3, a4);
}