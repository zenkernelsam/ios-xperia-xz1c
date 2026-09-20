// -[DLWMDNSSocket handleQueryRecordWithServiceRef:flags:interfaceIndex:errorCode:fullname:rrtype:rrclass:rdlen:rdata:ttl:] @ 0x1001c0ee0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMDNSSocket handleQueryRecordWithServiceRef:flags:interfaceIndex:errorCode:fullname:rrtype:rrclass:rdlen:rdata:ttl:](
        DLWMDNSSocket *self,
        SEL a2,
        _DNSServiceRef_t *a3,
        unsigned int a4,
        unsigned int a5,
        int a6,
        const char *a7,
        unsigned __int16 a8,
        unsigned __int16 a9,
        unsigned __int16 a10,
        const void *a11,
        unsigned int a12)
{
  __int64 v12; // x25
  __int64 v13; // x23
  char v14; // w24
  NSValue *v17; // x19
  NSMutableDictionary *v18; // x26
  void *v19; // x20
  DLWLogger *v20; // x24
  void *v21; // x25
  id v22; // x23
  void *v23; // x25
  dispatch_time_t v24; // x24
  OS_dispatch_queue *v25; // x25
  _QWORD block[6]; // [xsp+10h] [xbp-70h] BYREF

  v12 = a8;
  v13 = *(_QWORD *)&a6;
  v14 = a4;
  v17 = objc_retainAutoreleasedReturnValue(
          +[NSValue valueWithPointer:](
            &OBJC_CLASS___NSValue,
            "valueWithPointer:",
            a3,
            *(_QWORD *)&a4,
            *(_QWORD *)&a5,
            *(_QWORD *)&a6,
            a7));
  v18 = objc_retainAutoreleasedReturnValue(-[DLWMDNSSocket queryInfos](self, "queryInfos"));
  v19 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v18, "objectForKeyedSubscript:", v17));
  objc_release(v18);
  if ( v19 )
  {
    if ( (_DWORD)v13 )
    {
      if ( byte_100804E10 == 1 )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "name"));
        -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("dns over mdns response error => %d, %@"), v13, v21);
        objc_release(v21);
        objc_release(v20);
      }
      -[DLWMDNSSocket removeQueryInfoForServiceRef:](self, "removeQueryInfoForServiceRef:", a3);
    }
    else if ( a10 && (v14 & 2) != 0 && a11 )
    {
      v22 = objc_retainAutoreleasedReturnValue(
              -[DLWMDNSSocket answerRecordWithRRtype:rrclass:rdlen:rdata:ttl:](
                self,
                "answerRecordWithRRtype:rrclass:rdlen:rdata:ttl:",
                v12,
                a9));
      if ( v22 )
      {
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "answerRecords"));
        objc_msgSend(v23, "addObject:", v22);
        objc_release(v23);
        if ( (v14 & 1) != 0 )
        {
          if ( ((unsigned int)objc_msgSend(v19, "responseScheduled") & 1) == 0 )
          {
            objc_msgSend(v19, "setResponseScheduled:", 1);
            v24 = dispatch_time(0, 1000000000);
            v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
            block[0] = _NSConcreteStackBlock;
            block[1] = 3254779904LL;
            block[2] = sub_1001C1104;
            block[3] = &unk_100718800;
            block[4] = self;
            block[5] = a3;
            dispatch_after(v24, (dispatch_queue_t)v25, block);
            objc_release(v25);
          }
        }
        else
        {
          -[DLWMDNSSocket sendResponseForServiceRef:](self, "sendResponseForServiceRef:", a3);
        }
      }
      objc_release(v22);
    }
  }
  objc_release(v19);
  objc_release(v17);
}
