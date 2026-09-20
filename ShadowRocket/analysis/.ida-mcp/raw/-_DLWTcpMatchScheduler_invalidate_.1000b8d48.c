// -[DLWTcpMatchScheduler invalidate] @ 0x1000b8d48
void __cdecl -[DLWTcpMatchScheduler invalidate](DLWTcpMatchScheduler *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries"));
  -[NSMutableDictionary removeAllObjects](v3, "removeAllObjects");
  objc_release(v3);
  -[DLWTcpMatchScheduler setScheduledDeadline:](self, "setScheduledDeadline:", 0);
  -[DLWTcpMatchScheduler setScheduledUUID:](self, "setScheduledUUID:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer"));
    dispatch_source_cancel((dispatch_source_t)v5);
    objc_release(v5);
    -[DLWTcpMatchScheduler setTimer:](self, "setTimer:", 0);
  }
}
