// -[DLWDNSQuery writeTo:type:] @ 0x1000d9be4
void __cdecl -[DLWDNSQuery writeTo:type:](DLWDNSQuery *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWLogger *v8; // x22
  __int64 v9; // x23
  NSString *v10; // x21
  void *v11; // x24
  id v12; // x22
  NSData *v13; // x22
  DLWLogger *v14; // x22
  __int64 v15; // x23
  NSString *v16; // x24
  void *v17; // x25
  void *v18; // x0
  DLWLogger *v19; // x2
  __int64 v20; // x3
  DLWLogger *v21; // x22
  __int64 v22; // x23
  NSString *v23; // x24
  void *v24; // x25
  DLWLogger *v25; // x22
  __int64 v26; // x23
  NSString *v27; // x24
  void *v28; // x25
  id v29; // x22
  DLWLogger *v30; // x22
  __int64 v31; // x23
  NSString *v32; // x24
  void *v33; // x25

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( !(unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("again")) )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "socketId"));
    -[DLWDNSQuery addSocketId:](self, "addSocketId:", v12);
    objc_release(v12);
    goto LABEL_6;
  }
  if ( !(unsigned int)objc_msgSend(v6, "isConnecting") )
  {
LABEL_6:
    v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery payload](self, "payload"));
    objc_release(v13);
    if ( v13 )
    {
      if ( byte_100804E10 == 1 )
      {
        v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v15 = -[DLWDNSQuery queryId](self, "queryId");
        v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "server"));
        -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("dns query <%u> %@ send %@ to %@"), v15, v7, v16, v17);
        objc_release(v17);
        objc_release(v16);
        objc_release(v14);
      }
      v8 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[DLWDNSQuery rawData](self, "rawData"));
      v18 = v6;
      v19 = v8;
      v20 = 255;
    }
    else if ( -[DLWDNSQuery supportsHTTPS](self, "supportsHTTPS") )
    {
      if ( byte_100804E10 == 1 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v22 = -[DLWDNSQuery queryId](self, "queryId");
        v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
        v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "server"));
        -[DLWLogger log:format:](
          v21,
          "log:format:",
          3,
          CFSTR("dns query <%u> %@ send https %@ to %@"),
          v22,
          v7,
          v23,
          v24);
        objc_release(v24);
        objc_release(v23);
        objc_release(v21);
      }
      v8 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[DLWDNSQuery httpsData](self, "httpsData"));
      v18 = v6;
      v19 = v8;
      v20 = 65;
    }
    else
    {
      if ( -[DLWDNSQuery supportsIPv6](self, "supportsIPv6") || -[DLWDNSQuery supportsIP4P](self, "supportsIP4P") )
      {
        if ( byte_100804E10 == 1 )
        {
          v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v26 = -[DLWDNSQuery queryId](self, "queryId");
          v27 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
          v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "server"));
          -[DLWLogger log:format:](
            v25,
            "log:format:",
            3,
            CFSTR("dns query <%u> %@ send ipv6 %@ to %@"),
            v26,
            v7,
            v27,
            v28);
          objc_release(v28);
          objc_release(v27);
          objc_release(v25);
        }
        v29 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery aaaaData](self, "aaaaData"));
        objc_msgSend(v6, "writeDNSData:type:", v29, 28);
        objc_release(v29);
      }
      if ( byte_100804E10 == 1 )
      {
        v30 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v31 = -[DLWDNSQuery queryId](self, "queryId");
        v32 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
        v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "server"));
        -[DLWLogger log:format:](
          v30,
          "log:format:",
          3,
          CFSTR("dns query <%u> %@ send ipv4 %@ to %@"),
          v31,
          v7,
          v32,
          v33);
        objc_release(v33);
        objc_release(v32);
        objc_release(v30);
      }
      v8 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[DLWDNSQuery aData](self, "aData"));
      v18 = v6;
      v19 = v8;
      v20 = 1;
    }
    objc_msgSend(v18, "writeDNSData:type:", v19, v20);
    goto LABEL_23;
  }
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = -[DLWDNSQuery queryId](self, "queryId");
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "server"));
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("dns query <%u> %@ cancel %@ to %@"), v9, v7, v10, v11);
    objc_release(v11);
    objc_release(v10);
LABEL_23:
    objc_release(v8);
  }
  objc_release(v7);
  objc_release(v6);
}
