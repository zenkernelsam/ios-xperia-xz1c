// -[DLWUdpTunnel logRelayResultWithMeta:result:] @ 0x1001b89bc size=0x2a8
void __cdecl -[DLWUdpTunnel logRelayResultWithMeta:result:](DLWUdpTunnel *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x21
  void *v9; // x23
  const __CFString *v10; // x2
  NSString *v11; // x23
  void *v12; // x25
  void *v13; // x26
  NSNumber *v14; // x27
  NSDictionary *v15; // x24
  DLWLogger *v16; // x25
  void *v17; // x26
  id v18; // x22
  _QWORD v19[5]; // [xsp+18h] [xbp-A8h] BYREF
  _QWORD v20[5]; // [xsp+40h] [xbp-80h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( -[DLWUdpTunnel verbose](self, "verbose") || byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
    v9 = objc_msgSend(v6, "port");
    if ( (unsigned int)objc_msgSend(v8, "containsString:", CFSTR(":")) )
      v10 = CFSTR("[%@]:%hu");
    else
      v10 = CFSTR("%@:%hu");
    v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", v10, v8, v9));
    v19[0] = CFSTR("result");
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "string"));
    v20[0] = v12;
    v19[1] = CFSTR("type");
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "policyName"));
    v20[1] = v13;
    v20[2] = v11;
    v19[2] = CFSTR("url");
    v19[3] = CFSTR("ns");
    v14 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithUnsignedInt:](
              &OBJC_CLASS___NSNumber,
              "numberWithUnsignedInt:",
              objc_msgSend(v7, "elapsed")));
    v19[4] = CFSTR("ua");
    v20[3] = v14;
    v20[4] = CFSTR("UDP Relay");
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v20,
              v19,
              5));
    objc_release(v14);
    objc_release(v13);
    objc_release(v12);
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(-[NSDictionary logDescription](v15, "logDescription"));
      -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("udp tunnel match rule => %@"), v17);
      objc_release(v17);
      objc_release(v16);
    }
    if ( -[DLWUdpTunnel verbose](self, "verbose") )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWLoggingManager requestManager](&OBJC_CLASS___DLWLoggingManager, "requestManager"));
      objc_msgSend(v18, "saveRequestRecord:", v15);
      objc_release(v18);
    }
    objc_release(v15);
    objc_release(v11);
    objc_release(v8);
  }
  objc_release(v7);
  objc_release(v6);
}