// -[DLWTailscaleSocket shouldUseWireGuardDeadlineSchedulingWithNext:] @ 0x1001310ac
bool __cdecl -[DLWTailscaleSocket shouldUseWireGuardDeadlineSchedulingWithNext:](
        DLWTailscaleSocket *self,
        SEL a2,
        unsigned __int64 a3)
{
  tailscale_client *tc; // x0

  LODWORD(tc) = -[DLWTailscaleSocket usesDemandTickScheduling](self, "usesDemandTickScheduling");
  if ( (_DWORD)tc )
  {
    tc = self->_tc;
    if ( tc )
    {
      if ( (unsigned int)tailscale_client_get_state(tc) == 4
        || -[DLWTailscaleSocket wireGuardSessionReady](self, "wireGuardSessionReady") )
      {
        LOBYTE(tc) = 1;
      }
      else
      {
        LOBYTE(tc) = -[DLWTailscaleSocket wireGuardTickDueForNext:](self, "wireGuardTickDueForNext:", a3);
      }
    }
  }
  return (char)tc;
}
