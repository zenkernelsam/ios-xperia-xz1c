// -[DLWSSHSession scheduleHeartbeatTimerAfterSeconds:] @ 0x1000e6a18 size=0x44
void __cdecl -[DLWSSHSession scheduleHeartbeatTimerAfterSeconds:](DLWSSHSession *self, SEL a2, int a3)
{
  unsigned int v3; // w20
  DLWDispatchTimer *v4; // x19

  if ( a3 <= 1 )
    v3 = 1;
  else
    v3 = a3;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession heartbeatTimer](self, "heartbeatTimer"));
  -[DLWDispatchTimer startAfterAdaptive:](v4, "startAfterAdaptive:", 1000000000LL * v3);
  objc_release(v4);
}