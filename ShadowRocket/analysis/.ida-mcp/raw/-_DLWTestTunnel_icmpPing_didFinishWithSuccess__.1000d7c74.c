// -[DLWTestTunnel icmpPing:didFinishWithSuccess:] @ 0x1000d7c74 size=0x368
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTestTunnel icmpPing:didFinishWithSuccess:](DLWTestTunnel *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x21
  id v6; // x19
  unsigned int v7; // w22
  NSMutableDictionary *v8; // x22
  void *v9; // x23
  NSMutableArray *v10; // x22
  void *v11; // x23
  DLWMessageChannel *v12; // x22
  void *v13; // x23
  NSNumber *v14; // x24
  NSNumber *v15; // x21
  NSMutableDictionary *v16; // x26
  NSNumber *v17; // x25
  NSDictionary *v18; // x27
  NSMutableDictionary *v19; // x21
  void *v20; // x22
  DLWDispatchTimer *v21; // x20
  DLWLogger *v22; // x20
  DLWLogger *v23; // x0
  DLWLogger *v24; // x21
  _QWORD v25[5]; // [xsp+18h] [xbp-A8h] BYREF
  _QWORD v26[5]; // [xsp+40h] [xbp-80h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = (unsigned int)objc_msgSend(v6, "sentinel");
  if ( v7 == -[DLWTestTunnel sentinel](self, "sentinel") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "userData"));
    -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v9);
    objc_release(v9);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pendingServers](self, "pendingServers"));
    v11 = -[NSMutableArray count](v10, "count");
    objc_release(v10);
    if ( v11 )
      -[DLWTestTunnel testPendingServersWithMethod:](self, "testPendingServersWithMethod:", CFSTR("ICMP"));
    -[DLWTestTunnel setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel channel](self, "channel"));
    v25[0] = CFSTR("uuid");
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "userData"));
    v26[0] = v13;
    v26[1] = CFSTR("ICMP");
    v25[1] = CFSTR("method");
    v25[2] = CFSTR("seconds");
    objc_msgSend(v6, "seconds");
    v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:"));
    v26[2] = v14;
    v25[3] = CFSTR("success");
    v15 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v4));
    v26[3] = v15;
    v25[4] = CFSTR("finished");
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithInt:](
              &OBJC_CLASS___NSNumber,
              "numberWithInt:",
              -[NSMutableDictionary count](v16, "count") == 0));
    v26[4] = v17;
    v18 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v26,
              v25,
              5));
    -[DLWMessageChannel postMessage:](v12, "postMessage:", v18);
    objc_release(v18);
    objc_release(v17);
    objc_release(v16);
    objc_release(v15);
    objc_release(v14);
    objc_release(v13);
    objc_release(v12);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
    v20 = -[NSMutableDictionary count](v19, "count");
    objc_release(v19);
    if ( !v20 )
    {
      v21 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel timer](self, "timer"));
      -[DLWDispatchTimer startAtForever](v21, "startAtForever");
      objc_release(v21);
      if ( byte_100804E10 == 1 )
      {
        v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v22, "log:format:", 3, CFSTR("test server completed"));
        v23 = v22;
LABEL_9:
        objc_release(v23);
      }
    }
  }
  else if ( byte_100804E10 == 1 )
  {
    v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v24,
      "log:format:",
      3,
      CFSTR("test server sentinel dismatch %u => %u"),
      objc_msgSend(v6, "sentinel"),
      -[DLWTestTunnel sentinel](self, "sentinel"));
    v23 = v24;
    goto LABEL_9;
  }
  objc_release(v6);
}