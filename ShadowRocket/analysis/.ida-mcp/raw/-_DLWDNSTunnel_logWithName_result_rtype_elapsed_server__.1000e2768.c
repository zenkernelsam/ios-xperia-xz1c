// -[DLWDNSTunnel logWithName:result:rtype:elapsed:server:] @ 0x1000e2768 size=0x260
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSTunnel logWithName:result:rtype:elapsed:server:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        id a4,
        int a5,
        unsigned int a6,
        id a7)
{
  __int64 v8; // x23
  __int64 v9; // x24
  __CFString *v12; // x19
  __CFString *v13; // x20
  __CFString *v14; // x21
  const __CFString *v15; // x9
  NSString *v16; // x0
  NSString *v17; // x24
  const __CFString *v18; // x9
  const __CFString *v19; // x8
  NSNumber *v20; // x25
  NSDictionary *v21; // x23
  DLWLogger *v22; // x24
  void *v23; // x25
  id v24; // x22
  _QWORD v25[5]; // [xsp+8h] [xbp-98h] BYREF
  _QWORD v26[5]; // [xsp+30h] [xbp-70h] BYREF

  v8 = *(_QWORD *)&a6;
  v9 = *(_QWORD *)&a5;
  v12 = (__CFString *)objc_retain(a3);
  v13 = (__CFString *)objc_retain(a4);
  v14 = (__CFString *)objc_retain(a7);
  if ( v13 && !(_DWORD)v9 )
  {
    if ( strchr((char *)-[__CFString UTF8String](objc_retainAutorelease(v13), "UTF8String"), 58) )
      v9 = 28;
    else
      v9 = 1;
  }
  if ( v12 )
    v15 = v12;
  else
    v15 = &stru_100735290;
  v26[0] = v15;
  v16 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("%d"),
            v9,
            CFSTR("host"),
            CFSTR("type")));
  v17 = v16;
  if ( v13 )
    v18 = v13;
  else
    v18 = &stru_100735290;
  v26[1] = v16;
  v26[2] = v18;
  v25[2] = CFSTR("result");
  v25[3] = CFSTR("server");
  v19 = CFSTR("system");
  if ( v14 )
    v19 = v14;
  v26[3] = v19;
  v25[4] = CFSTR("elapsed");
  v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v8));
  v26[4] = v20;
  v21 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v26,
            v25,
            5));
  objc_release(v20);
  objc_release(v17);
  if ( byte_100804E10 == 1 )
  {
    v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v23 = objc_retainAutoreleasedReturnValue(-[NSDictionary logDescription](v21, "logDescription"));
    -[DLWLogger log:format:](v22, "log:format:", 3, CFSTR("dns response record => %@"), v23);
    objc_release(v23);
    objc_release(v22);
  }
  if ( -[DLWDNSTunnel verbose](self, "verbose") )
  {
    v24 = objc_retainAutoreleasedReturnValue(+[DLWLoggingManager dnsManager](&OBJC_CLASS___DLWLoggingManager, "dnsManager"));
    objc_msgSend(v24, "saveDnsRecord:", v21);
    objc_release(v24);
  }
  objc_release(v21);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
}