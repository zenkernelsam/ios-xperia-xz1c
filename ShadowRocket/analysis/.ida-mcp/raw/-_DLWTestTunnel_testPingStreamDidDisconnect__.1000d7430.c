// -[DLWTestTunnel testPingStreamDidDisconnect:] @ 0x1000d7430 size=0x414
void __cdecl -[DLWTestTunnel testPingStreamDidDisconnect:](DLWTestTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x22
  void *v7; // x23
  NSMutableArray *v8; // x21
  void *v9; // x22
  NSMutableDictionary *v10; // x21
  void *v11; // x22
  unsigned __int8 v12; // w23
  DLWMessageChannel *v13; // x21
  _BOOL8 v14; // x26
  void *v15; // x22
  void *v16; // x23
  double v17; // d0
  double v18; // d8
  double v19; // d0
  NSNumber *v20; // x24
  NSNumber *v21; // x25
  NSNumber *v22; // x26
  _QWORD *v23; // x2
  _QWORD *v24; // x3
  NSDictionary *v25; // x27
  NSMutableDictionary *v26; // x21
  void *v27; // x22
  DLWDispatchTimer *v28; // x20
  DLWLogger *v29; // x20
  _QWORD v30[5]; // [xsp+8h] [xbp-108h] BYREF
  _QWORD v31[5]; // [xsp+30h] [xbp-E0h] BYREF
  _QWORD v32[5]; // [xsp+58h] [xbp-B8h] BYREF
  _QWORD v33[5]; // [xsp+80h] [xbp-90h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
  -[NSMutableDictionary removeObjectForKey:](v5, "removeObjectForKey:", v7);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pendingServers](self, "pendingServers"));
  v9 = -[NSMutableArray count](v8, "count");
  objc_release(v8);
  if ( v9 )
    -[DLWTestTunnel testPendingServersWithMethod:](self, "testPendingServersWithMethod:", CFSTR("CONNECT"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
  v11 = -[NSMutableDictionary count](v10, "count");
  objc_release(v10);
  -[DLWTestTunnel setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v12 = (unsigned __int8)objc_msgSend(v4, "isSuccessful");
  v13 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel channel](self, "channel"));
  v14 = v11 == 0;
  if ( (v12 & 1) != 0 )
  {
    v30[0] = CFSTR("uuid");
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "uuid"));
    v31[0] = v16;
    v31[1] = CFSTR("CONNECT");
    v30[1] = CFSTR("method");
    v30[2] = CFSTR("seconds");
    objc_msgSend(v4, "connectTime");
    v18 = v17;
    objc_msgSend(v4, "responseTime");
    v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:", (v18 + v19) * 0.5));
    v31[2] = v20;
    v30[3] = CFSTR("success");
    v21 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v31[3] = v21;
    v30[4] = CFSTR("finished");
    v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v14));
    v31[4] = v22;
    v23 = v31;
    v24 = v30;
  }
  else
  {
    v32[0] = CFSTR("uuid");
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "uuid"));
    v33[0] = v16;
    v33[1] = CFSTR("CONNECT");
    v32[1] = CFSTR("method");
    v32[2] = CFSTR("seconds");
    v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
    v33[2] = v20;
    v32[3] = CFSTR("success");
    v21 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
    v33[3] = v21;
    v32[4] = CFSTR("finished");
    v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v14));
    v33[4] = v22;
    v23 = v33;
    v24 = v32;
  }
  v25 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v23,
            v24,
            5));
  -[DLWMessageChannel postMessage:](v13, "postMessage:", v25);
  objc_release(v25);
  objc_release(v22);
  objc_release(v21);
  objc_release(v20);
  objc_release(v16);
  objc_release(v15);
  objc_release(v13);
  v26 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel pingStreams](self, "pingStreams"));
  v27 = -[NSMutableDictionary count](v26, "count");
  objc_release(v26);
  if ( !v27 )
  {
    v28 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel timer](self, "timer"));
    -[DLWDispatchTimer startAtForever](v28, "startAtForever");
    objc_release(v28);
    if ( byte_100804E10 == 1 )
    {
      v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v29, "log:format:", 3, CFSTR("test server completed"));
      objc_release(v29);
    }
  }
  objc_release(v4);
}