// -[DLWDNSTunnel logRecordWithResult:domain:] @ 0x1000e251c size=0x24c
void __cdecl -[DLWDNSTunnel logRecordWithResult:domain:](DLWDNSTunnel *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  DLWTcpTunnel *v7; // x21
  unsigned int v8; // w23
  __CFString *v9; // x21
  const __CFString *v10; // x0
  __CFString *v11; // x22
  const __CFString *v12; // x8
  const __CFString *v13; // x9
  NSNumber *v14; // x25
  NSDictionary *v15; // x24
  DLWLogger *v16; // x25
  void *v17; // x26
  id v18; // x23
  const __CFString *v19; // [xsp+8h] [xbp-98h] BYREF
  const __CFString *v20; // [xsp+10h] [xbp-90h]
  const __CFString *v21; // [xsp+18h] [xbp-88h]
  const __CFString *v22; // [xsp+20h] [xbp-80h]
  const __CFString *v23; // [xsp+28h] [xbp-78h]
  _QWORD v24[5]; // [xsp+30h] [xbp-70h] BYREF

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
  v8 = -[DLWTcpTunnel verbose](v7, "verbose");
  objc_release(v7);
  if ( (byte_100804E10 & 1) != 0 || v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "policyName"));
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "string"));
    v11 = (__CFString *)v10;
    v19 = CFSTR("url");
    v20 = CFSTR("ua");
    v24[0] = v6;
    v24[1] = CFSTR("TCP Stream");
    v12 = &stru_100735290;
    v21 = CFSTR("type");
    v22 = CFSTR("result");
    if ( v9 )
      v13 = v9;
    else
      v13 = &stru_100735290;
    if ( v10 )
      v12 = v10;
    v24[2] = v13;
    v24[3] = v12;
    v23 = CFSTR("ns");
    v14 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithUnsignedInt:](
              &OBJC_CLASS___NSNumber,
              "numberWithUnsignedInt:",
              objc_msgSend(v5, "elapsed")));
    v24[4] = v14;
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v24,
              &v19,
              5));
    objc_release(v14);
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(-[NSDictionary logDescription](v15, "logDescription"));
      -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("dns match record tcp rule => %@"), v17, v19, v20, v21, v22);
      objc_release(v17);
      objc_release(v16);
    }
    if ( v8 )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWLoggingManager requestManager](&OBJC_CLASS___DLWLoggingManager, "requestManager"));
      objc_msgSend(v18, "saveRequestRecord:", v15);
      objc_release(v18);
    }
    objc_release(v15);
    objc_release(v11);
    objc_release(v9);
  }
  objc_release(v6);
  objc_release(v5);
}