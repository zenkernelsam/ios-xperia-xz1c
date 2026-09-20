// -[DLWTailscaleSocket wireGuardTickDueForNext:] @ 0x100131068
bool __cdecl -[DLWTailscaleSocket wireGuardTickDueForNext:](DLWTailscaleSocket *self, SEL a2, unsigned __int64 a3)
{
  if ( a3 == -1 )
    return 0;
  if ( a3 )
    return wireguard_sys_now_ns(self, a2) >= a3;
  return 1;
}
