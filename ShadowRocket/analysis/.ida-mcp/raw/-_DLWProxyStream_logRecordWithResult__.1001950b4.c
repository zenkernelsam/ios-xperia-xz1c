// -[DLWProxyStream logRecordWithResult:] @ 0x1001950b4
void __cdecl -[DLWProxyStream logRecordWithResult:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWTcpTunnel *v5; // x20
  unsigned int v6; // w21
  id v7; // x20
  const __CFString *v8; // x22
  __CFString *v9; // x24
  NSString *v10; // x0
  NSString *v11; // x26
  const __CFString *v12; // x8
  const __CFString *v13; // x11
  const __CFString *v14; // x8
  NSNumber *v15; // x27
  NSDictionary *v16; // x25
  DLWLogger *v17; // x26
  NSNumber *v18; // x23
  void *v19; // x27
  id v20; // x21
  DLWLogger *v21; // x0
  DLWLogger *v22; // x21
  NSNumber *v23; // x22
  _QWORD v24[5]; // [xsp+18h] [xbp-A8h] BYREF
  _QWORD v25[5]; // [xsp+40h] [xbp-80h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
  v6 = -[DLWTcpTunnel verbose](v5, "verbose");
  objc_release(v5);
  if ( (byte_100804E10 & 1) != 0 || v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream requestUrlString](self, "requestUrlString"));
    if ( v7 )
    {
      if ( v4 )
      {
        v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "policyName"));
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "string"));
        v25[0] = v7;
        v24[0] = CFSTR("url");
        v24[1] = CFSTR("ua");
        v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream userAgent](self, "userAgent"));
        v11 = v10;
        v12 = CFSTR("TCP Stream");
        if ( v10 )
          v12 = (const __CFString *)v10;
        if ( v8 )
          v13 = v8;
        else
          v13 = &stru_100735290;
        v25[1] = v12;
        v25[2] = v13;
        v24[2] = CFSTR("type");
        v24[3] = CFSTR("result");
        if ( v9 )
          v14 = v9;
        else
          v14 = &stru_100735290;
        v25[3] = v14;
        v24[4] = CFSTR("ns");
        v15 = objc_retainAutoreleasedReturnValue(
                +[NSNumber numberWithUnsignedInt:](
                  &OBJC_CLASS___NSNumber,
                  "numberWithUnsignedInt:",
                  objc_msgSend(v4, "elapsed")));
        v25[4] = v15;
        v16 = objc_retainAutoreleasedReturnValue(
                +[NSDictionary dictionaryWithObjects:forKeys:count:](
                  &OBJC_CLASS___NSDictionary,
                  "dictionaryWithObjects:forKeys:count:",
                  v25,
                  v24,
                  5));
        objc_release(v15);
        objc_release(v11);
        if ( byte_100804E10 == 1 )
        {
          v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v19 = objc_retainAutoreleasedReturnValue(-[NSDictionary logDescription](v16, "logDescription"));
          -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("proxy stream <%@> tcp rule => %@"), v18, v19);
          objc_release(v19);
          objc_release(v18);
          objc_release(v17);
        }
        if ( v6 )
        {
          v20 = objc_retainAutoreleasedReturnValue(+[DLWLoggingManager requestManager](&OBJC_CLASS___DLWLoggingManager, "requestManager"));
          objc_msgSend(v20, "saveRequestRecord:", v16);
          objc_release(v20);
        }
        objc_release(v16);
        objc_release(v9);
        v21 = (DLWLogger *)v8;
        goto LABEL_20;
      }
      if ( byte_100804E10 == 1 )
      {
        v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v23 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](v22, "log:format:", 3, CFSTR("proxy stream <%@> tcp no match => %@"), v23, v7);
        objc_release(v23);
        v21 = v22;
LABEL_20:
        objc_release(v21);
      }
    }
    objc_release(v7);
  }
  objc_release(v4);
}
