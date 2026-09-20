// -[DLWTcpMatchScheduler scheduleTimerAtDeadline:uuid:] @ 0x1000b858c
void __cdecl -[DLWTcpMatchScheduler scheduleTimerAtDeadline:uuid:](
        DLWTcpMatchScheduler *self,
        SEL a2,
        unsigned __int64 a3,
        id a4)
{
  id v6; // x21
  dispatch_time_t v7; // x0
  unsigned __int64 v8; // x22
  OS_dispatch_source *v9; // x21

  v6 = objc_retain(a4);
  -[DLWTcpMatchScheduler setupTimerIfNeeded](self, "setupTimerIfNeeded");
  v7 = dispatch_time(0, 0);
  if ( a3 >= v7 )
    v8 = a3 - v7;
  else
    v8 = 0;
  -[DLWTcpMatchScheduler setScheduledDeadline:](self, "setScheduledDeadline:", a3);
  -[DLWTcpMatchScheduler setScheduledUUID:](self, "setScheduledUUID:", v6);
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer"));
  dispatch_source_set_timer(
    (dispatch_source_t)v9,
    a3,
    0xFFFFFFFFFFFFFFFFLL,
    -[DLWTcpMatchScheduler leewayForDelay:](self, "leewayForDelay:", v8));
  objc_release(v9);
}
