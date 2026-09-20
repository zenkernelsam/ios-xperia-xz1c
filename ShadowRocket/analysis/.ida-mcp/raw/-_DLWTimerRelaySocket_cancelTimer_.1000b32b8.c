// -[DLWTimerRelaySocket cancelTimer] @ 0x1000b32b8
void __cdecl -[DLWTimerRelaySocket cancelTimer](DLWTimerRelaySocket *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTimerRelaySocket timer](self, "timer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTimerRelaySocket timer](self, "timer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWTimerRelaySocket setTimer:](self, "setTimer:", 0);
  }
}
