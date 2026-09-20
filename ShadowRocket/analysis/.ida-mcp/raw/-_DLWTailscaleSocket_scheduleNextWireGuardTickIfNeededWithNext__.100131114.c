// -[DLWTailscaleSocket scheduleNextWireGuardTickIfNeededWithNext:] @ 0x100131114
bool __cdecl -[DLWTailscaleSocket scheduleNextWireGuardTickIfNeededWithNext:](
        DLWTailscaleSocket *self,
        SEL a2,
        unsigned __int64 a3)
{
  DLWDispatchTimer *v5; // x21
  unsigned int v6; // w22
  __int64 v7; // x20
  unsigned __int64 v8; // x0
  DLWDispatchTimer *v9; // x19

  v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
  if ( v5 )
  {
    v6 = -[DLWTailscaleSocket shouldUseWireGuardDeadlineSchedulingWithNext:](
           self,
           "shouldUseWireGuardDeadlineSchedulingWithNext:",
           a3);
    objc_release(v5);
    if ( !v6 || a3 == -1 )
    {
      LOBYTE(v5) = 0;
    }
    else
    {
      if ( a3 )
      {
        v8 = wireguard_sys_now_ns();
        if ( a3 <= v8 )
          v7 = 1;
        else
          v7 = a3 - v8;
      }
      else
      {
        v7 = 1;
      }
      self->_tickFastMode = 0;
      self->_tickTimerParked = 0;
      LOBYTE(v5) = 1;
      self->_tickWireGuardDeadlineMode = 1;
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
      -[DLWDispatchTimer startAfterAdaptive:](v9, "startAfterAdaptive:", v7);
      objc_release(v9);
    }
  }
  return (char)v5;
}
