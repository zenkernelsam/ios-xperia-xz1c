// -[DLWDNSQueryScheduler addQuery:] @ 0x1000a302c
void __cdecl -[DLWDNSQueryScheduler addQuery:](DLWDNSQueryScheduler *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableSet *v5; // x21
  OS_dispatch_source *v6; // x21
  double v7; // d0
  double v8; // d0
  double v9; // d8
  double v10; // d0
  double v11; // d9

  v4 = objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries"));
    -[NSMutableSet addObject:](v5, "addObject:", v4);
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler timer](self, "timer"));
    if ( v6 && (-[DLWDNSQueryScheduler scheduledFireTime](self, "scheduledFireTime"), v7 != 0.0) )
    {
      objc_msgSend(v4, "nextRetryTime");
      v9 = v8;
      -[DLWDNSQueryScheduler scheduledFireTime](self, "scheduledFireTime");
      v11 = v10;
      objc_release(v6);
      if ( v9 >= v11 )
        goto LABEL_6;
    }
    else
    {
      objc_release(v6);
    }
    objc_msgSend(v4, "nextRetryTime");
    -[DLWDNSQueryScheduler scheduleTimerAtTime:](self, "scheduleTimerAtTime:");
  }
LABEL_6:
  objc_release(v4);
}
