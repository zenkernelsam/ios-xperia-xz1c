// -[DLWMDNSSocket queryRecordWithInfo:] @ 0x1001c0b00
void __cdecl -[DLWMDNSSocket queryRecordWithInfo:](DLWMDNSSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x22
  void *v7; // x21
  const char *v8; // x22
  uint16_t v9; // w23
  unsigned int v10; // w0
  uint16_t v11; // w5
  __int64 v12; // x22
  NSValue *v13; // x21
  NSMutableDictionary *v14; // x22
  _DNSServiceRef_t *v15; // x22
  OS_dispatch_queue *v16; // x23
  __int64 v17; // x22
  DLWLogger *v18; // x23
  void *v19; // x24
  void *v20; // x20
  void *v21; // x0
  id v22; // x22
  dispatch_time_t v23; // x23
  OS_dispatch_queue *v24; // x24
  id v25; // x22
  _QWORD block[5]; // [xsp+18h] [xbp-78h] BYREF
  id v27; // [xsp+40h] [xbp-50h]
  id v28; // [xsp+48h] [xbp-48h]
  DNSServiceRef v29; // [xsp+50h] [xbp-40h]
  DNSServiceRef sdRef; // [xsp+58h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
  v6 = -[NSMutableDictionary count](v5, "count");
  objc_release(v5);
  if ( (unsigned __int64)v6 >= 0x101 )
    -[DLWMDNSSocket clearQueryInfos](self, "clearQueryInfos");
  sdRef = 0;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
  v8 = (const char *)objc_msgSend(objc_retainAutorelease(v7), "UTF8String");
  v9 = (unsigned __int16)objc_msgSend(v4, "rrtype");
  v10 = (unsigned int)objc_msgSend(v4, "rrclass");
  if ( v10 <= 1 )
    v11 = 1;
  else
    v11 = v10;
  v12 = DNSServiceQueryRecord(&sdRef, 0x400u, 0, v8, v9, v11, (DNSServiceQueryRecordReply)sub_1001C0E24, self);
  objc_release(v7);
  if ( !(_DWORD)v12 && sdRef )
  {
    objc_msgSend(v4, "setServiceRef:");
    v13 = objc_retainAutoreleasedReturnValue(+[NSValue valueWithPointer:](&OBJC_CLASS___NSValue, "valueWithPointer:", sdRef));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v4, v13);
    objc_release(v14);
    v15 = sdRef;
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v17 = DNSServiceSetDispatchQueue(v15, (dispatch_queue_t)v16);
    objc_release(v16);
    if ( (_DWORD)v17 )
    {
      if ( byte_100804E10 == 1 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
        -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("dns over mdns dispatch queue error => %d, %@"), v17, v19);
        objc_release(v19);
        objc_release(v18);
      }
      -[DLWMDNSSocket removeQueryInfoForServiceRef:](self, "removeQueryInfoForServiceRef:", sdRef);
      goto LABEL_16;
    }
    v22 = objc_retain(v4);
    v23 = dispatch_time(0, 4000000000LL);
    v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001C0E64;
    block[3] = &unk_1007188F0;
    block[4] = self;
    v13 = objc_retain(v13);
    v27 = v13;
    v28 = v22;
    v29 = sdRef;
    v25 = objc_retain(v22);
    dispatch_after(v23, (dispatch_queue_t)v24, block);
    objc_release(v24);
    -[DLWDNSBaseSocket setTxPackets:](
      self,
      "setTxPackets:",
      (char *)-[DLWDNSBaseSocket txPackets](self, "txPackets") + 1);
    objc_release(v28);
    objc_release(v27);
    v21 = v25;
LABEL_15:
    objc_release(v21);
LABEL_16:
    objc_release(v13);
    goto LABEL_17;
  }
  if ( byte_100804E10 == 1 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
    -[NSValue log:format:](v13, "log:format:", 3, CFSTR("dns over mdns query error => %d, %@"), v12, v20);
    v21 = v20;
    goto LABEL_15;
  }
LABEL_17:
  objc_release(v4);
}
