// -[DLWProxyStream udpSocket:didReceiveData:fromAddress:withFilterContext:] @ 0x10019a76c
void __cdecl -[DLWProxyStream udpSocket:didReceiveData:fromAddress:withFilterContext:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v9; // x19
  id v10; // x21
  id v11; // x20
  NSData *v12; // x23
  NSData *v13; // x23
  unsigned __int8 v14; // w24
  DLWLogger *v15; // x23
  NSNumber *v16; // x22
  void *v17; // x0
  unsigned __int64 v18; // x24
  DLWLogger *v19; // x0
  DLWDNSContext *v20; // x26
  DLWLogger *v21; // x25
  void *v22; // x24
  NSString *v23; // x21
  NSMutableDictionary *v24; // x26
  void *v25; // x25
  DLWLogger *v26; // x24
  NSNumber *v27; // x22
  DLWLogger *v28; // x24
  NSNumber *v29; // x25
  id v30; // [xsp+20h] [xbp-50h] BYREF
  unsigned __int8 v31; // [xsp+2Dh] [xbp-43h] BYREF
  unsigned __int16 v32; // [xsp+2Eh] [xbp-42h] BYREF

  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v11 = objc_retain(a5);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5Address](self, "socks5Address"));
  objc_release(v12);
  if ( !v12 )
  {
    -[DLWProxyStream setSocks5Address:](self, "setSocks5Address:", v11);
LABEL_6:
    v31 = 0;
    v30 = 0;
    v18 = -[DLWProxyStream socks5ParseAddress:host:port:type:](
            self,
            "socks5ParseAddress:host:port:type:",
            v10,
            &v30,
            &v32,
            &v31);
    v19 = (DLWLogger *)objc_retain(v30);
    v15 = v19;
    if ( v18 )
    {
      if ( (unsigned int)-[DLWLogger isFakeIp](v19, "isFakeIp") )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
        v21 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[DLWDNSContext domainOfAddress:](v20, "domainOfAddress:", v15));
        objc_release(v20);
        if ( !v21 )
        {
          if ( byte_100804E10 == 1 )
          {
            v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v29 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
            -[DLWLogger log:format:](
              v28,
              "log:format:",
              0,
              CFSTR("proxy stream <%@> invalid dummy ip => %@:%hu"),
              v29,
              v15,
              -[DLWScriptStream port](self, "port"));
            objc_release(v29);
            objc_release(v28);
          }
          -[DLWProxyStream socks5Reject](self, "socks5Reject");
          goto LABEL_17;
        }
        objc_release(v15);
        v15 = v21;
      }
      -[DLWScriptStream setHost:](self, "setHost:", v15);
      -[DLWScriptStream setPort:](self, "setPort:", v32);
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "subdataWithRange:", v18, (char *)objc_msgSend(
                                                                                                     v10,
                                                                                                     "length") - v18));
      objc_release(v10);
      v23 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v15, v32));
      v24 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream relaySockets](self, "relaySockets"));
      v25 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v24, "objectForKeyedSubscript:", v23));
      objc_release(v24);
      if ( v25 )
      {
        objc_msgSend(v25, "writePayload:host:port:", v22, v15, v32);
      }
      else
      {
        objc_msgSend(v9, "pauseReceiving");
        -[DLWProxyStream socks5LookupHost:port:type:data:](self, "socks5LookupHost:port:type:data:", v15, v32, v31, v22);
      }
      objc_release(v25);
      objc_release(v23);
      v10 = v22;
    }
    else if ( byte_100804E10 == 1 )
    {
      v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v27 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v26,
        "log:format:",
        0,
        CFSTR("proxy stream <%@> socks5 local receive data error => %ld data=> %ld"),
        v27,
        0,
        objc_msgSend(v10, "length"));
      objc_release(v27);
      v17 = v26;
      goto LABEL_14;
    }
LABEL_17:
    objc_release(v15);
    goto LABEL_18;
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream socks5Address](self, "socks5Address"));
  v14 = -[NSData isEqualToData:](v13, "isEqualToData:", v11);
  objc_release(v13);
  if ( (v14 & 1) != 0 )
    goto LABEL_6;
  if ( byte_100804E10 == 1 )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](
      v15,
      "log:format:",
      3,
      CFSTR("proxy stream <%@> socks5 local receive data error address"),
      v16);
    v17 = v16;
LABEL_14:
    objc_release(v17);
    goto LABEL_17;
  }
LABEL_18:
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
}
