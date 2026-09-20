// -[DLWTcpMatchScheduler scheduleUUID:delay:] @ 0x1000b8858
void __cdecl -[DLWTcpMatchScheduler scheduleUUID:delay:](
        DLWTcpMatchScheduler *self,
        SEL a2,
        id a3,
        unsigned __int64 a4)
{
  id v6; // x19
  NSMutableDictionary *v7; // x23
  void *v8; // x21
  __int64 v9; // x1
  NSMutableDictionary *v10; // x23
  NSNumber *v11; // x23
  unsigned int v12; // w24
  unsigned __int64 v13; // x23
  NSNumber *v14; // x25
  void *v15; // x0
  void *v16; // x22
  DLWTcpMatchScheduler *v17; // x0
  void *v18; // x2

  v6 = objc_retain(a3);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries"));
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v6));
    objc_release(v7);
    if ( !v8 )
    {
      v8 = (void *)objc_opt_new(&OBJC_CLASS___DLWTcpMatchEntry, v9);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v10, "setObject:forKeyedSubscript:", v8, v6);
      objc_release(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler scheduledUUID](self, "scheduledUUID"));
    v12 = -[NSNumber isEqualToNumber:](v11, "isEqualToNumber:", v6);
    objc_release(v11);
    v13 = -[DLWTcpMatchScheduler scheduledDeadline](self, "scheduledDeadline");
    objc_msgSend(v8, "setDeadline:", dispatch_time(0, a4));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler scheduledUUID](self, "scheduledUUID"));
    objc_release(v14);
    v15 = objc_msgSend(v8, "deadline");
    v16 = v15;
    if ( v14 )
    {
      if ( v12 )
      {
        if ( (unsigned __int64)v15 > v13 )
          goto LABEL_13;
      }
      else if ( v15 >= (void *)-[DLWTcpMatchScheduler scheduledDeadline](self, "scheduledDeadline") )
      {
        if ( !v13 )
LABEL_13:
          -[DLWTcpMatchScheduler scheduleNextDeadline](self, "scheduleNextDeadline");
LABEL_14:
        objc_release(v8);
        goto LABEL_15;
      }
      v18 = objc_msgSend(v8, "deadline");
      v17 = self;
    }
    else
    {
      v17 = self;
      v18 = v16;
    }
    -[DLWTcpMatchScheduler scheduleTimerAtDeadline:uuid:](v17, "scheduleTimerAtDeadline:uuid:", v18, v6);
    goto LABEL_14;
  }
LABEL_15:
  objc_release(v6);
}
