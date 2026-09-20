// -[DLWDNSQueryScheduler removeQuery:] @ 0x1000a30fc
void __cdecl -[DLWDNSQueryScheduler removeQuery:](DLWDNSQueryScheduler *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x20
  NSMutableSet *v6; // x21
  NSMutableSet *v7; // x21
  double v8; // d0
  double v9; // d0
  double v10; // d8
  double v11; // d0
  double v12; // d9

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 )
  {
    objc_msgSend(v4, "endQueryTimeout");
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries"));
    -[NSMutableSet removeObject:](v6, "removeObject:", v5);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries"));
    if ( -[NSMutableSet count](v7, "count")
      && (-[DLWDNSQueryScheduler scheduledFireTime](self, "scheduledFireTime"), v8 != 0.0) )
    {
      objc_msgSend(v5, "nextRetryTime");
      v10 = v9;
      -[DLWDNSQueryScheduler scheduledFireTime](self, "scheduledFireTime");
      v12 = v11;
      objc_release(v7);
      if ( v10 > v12 )
        goto LABEL_6;
    }
    else
    {
      objc_release(v7);
    }
    -[DLWDNSQueryScheduler scheduleNextTimer](self, "scheduleNextTimer");
  }
LABEL_6:
  objc_release(v5);
}
