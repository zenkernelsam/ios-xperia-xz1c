// -[DLWDNSQueryScheduler cancelTimer] @ 0x1000a29fc
void __cdecl -[DLWDNSQueryScheduler cancelTimer](DLWDNSQueryScheduler *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler timer](self, "timer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler timer](self, "timer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWDNSQueryScheduler setTimer:](self, "setTimer:", 0);
  }
  -[DLWDNSQueryScheduler setScheduledFireTime:](self, "setScheduledFireTime:", 0.0);
}
