// -[DLWHTTP2MitmSession logRecordWithResult:request:] @ 0x1000f1dbc size=0x364
void __cdecl -[DLWHTTP2MitmSession logRecordWithResult:request:](DLWHTTP2MitmSession *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWTcpTunnel *v8; // x21
  unsigned int v9; // w22
  void *v10; // x21
  const __CFString *v11; // x26
  __CFString *v12; // x25
  const __CFString *v13; // x0
  __CFString *v14; // x27
  const __CFString *v15; // x8
  const __CFString *v16; // x11
  const __CFString *v17; // x8
  NSNumber *v18; // x28
  NSDictionary *v19; // x26
  DLWLogger *v20; // x27
  NSNumber *v21; // x24
  void *v22; // x28
  void *v23; // x23
  id v24; // x22
  DLWLogger *v25; // x0
  DLWLogger *v26; // x22
  NSNumber *v27; // x23
  void *v28; // x24
  DLWLogger *v29; // [xsp+20h] [xbp-B0h]
  _QWORD v30[5]; // [xsp+28h] [xbp-A8h] BYREF
  _QWORD v31[5]; // [xsp+50h] [xbp-80h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
  v9 = -[DLWTcpTunnel verbose](v8, "verbose");
  objc_release(v8);
  if ( (byte_100804E10 & 1) != 0 || v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "fullURL"));
    if ( v10 )
    {
      if ( v6 )
      {
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "policyName"));
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "string"));
        v31[0] = v10;
        v30[0] = CFSTR("url");
        v30[1] = CFSTR("ua");
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "userAgent"));
        v14 = (__CFString *)v13;
        v15 = CFSTR("TCP Stream");
        if ( v13 )
          v15 = v13;
        v29 = (DLWLogger *)v11;
        if ( v11 )
          v16 = v11;
        else
          v16 = &stru_100735290;
        v31[1] = v15;
        v31[2] = v16;
        v30[2] = CFSTR("type");
        v30[3] = CFSTR("result");
        if ( v12 )
          v17 = v12;
        else
          v17 = &stru_100735290;
        v31[3] = v17;
        v30[4] = CFSTR("ns");
        v18 = objc_retainAutoreleasedReturnValue(
                +[NSNumber numberWithUnsignedInt:](
                  &OBJC_CLASS___NSNumber,
                  "numberWithUnsignedInt:",
                  objc_msgSend(v6, "elapsed")));
        v31[4] = v18;
        v19 = objc_retainAutoreleasedReturnValue(
                +[NSDictionary dictionaryWithObjects:forKeys:count:](
                  &OBJC_CLASS___NSDictionary,
                  "dictionaryWithObjects:forKeys:count:",
                  v31,
                  v30,
                  5));
        objc_release(v18);
        objc_release(v14);
        if ( byte_100804E10 == 1 )
        {
          v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession uuid](self, "uuid"));
          v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "uuid"));
          v23 = objc_retainAutoreleasedReturnValue(-[NSDictionary logDescription](v19, "logDescription"));
          -[DLWLogger log:format:](
            v20,
            "log:format:",
            3,
            CFSTR("http2 stream <%@> request <%@> tcp rule => %@"),
            v21,
            v22,
            v23);
          objc_release(v23);
          objc_release(v22);
          objc_release(v21);
          objc_release(v20);
        }
        if ( v9 )
        {
          v24 = objc_retainAutoreleasedReturnValue(+[DLWLoggingManager requestManager](&OBJC_CLASS___DLWLoggingManager, "requestManager"));
          objc_msgSend(v24, "saveRequestRecord:", v19);
          objc_release(v24);
        }
        objc_release(v19);
        objc_release(v12);
        v25 = v29;
        goto LABEL_20;
      }
      if ( byte_100804E10 == 1 )
      {
        v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v27 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession uuid](self, "uuid"));
        v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "uuid"));
        -[DLWLogger log:format:](
          v26,
          "log:format:",
          3,
          CFSTR("http2 stream <%@> request <%@> tcp no match => %@"),
          v27,
          v28,
          v10);
        objc_release(v28);
        objc_release(v27);
        v25 = v26;
LABEL_20:
        objc_release(v25);
      }
    }
    objc_release(v10);
  }
  objc_release(v7);
  objc_release(v6);
}