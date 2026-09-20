// -[DLWDNSTunnel resolve:options:ech:callbackQueue:block:] @ 0x1000e06c4 size=0x3b8
void __cdecl -[DLWDNSTunnel resolve:options:ech:callbackQueue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        unsigned __int64 a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x21
  id v15; // x22
  DLWDNSContext *v16; // x26
  void *v17; // x27
  id v18; // x23
  __int64 v19; // x1
  void *v20; // x26
  NSObject *v21; // x27
  OS_dispatch_queue *v22; // x28
  id v23; // x26
  NSObject *v24; // x27
  OS_dispatch_queue *v25; // x28
  NSObject *v26; // x25
  OS_dispatch_queue *v27; // x27
  id v28; // x24
  DLWLogger *v29; // x26
  void *v30; // x27
  void *v31; // x28
  _QWORD block[5]; // [xsp+20h] [xbp-100h] BYREF
  id v33; // [xsp+48h] [xbp-D8h]
  id v34; // [xsp+50h] [xbp-D0h]
  id v35; // [xsp+58h] [xbp-C8h]
  _QWORD v36[4]; // [xsp+60h] [xbp-C0h] BYREF
  id v37; // [xsp+80h] [xbp-A0h]
  _QWORD v38[4]; // [xsp+88h] [xbp-98h] BYREF
  id v39; // [xsp+A8h] [xbp-78h]
  id v40; // [xsp+B0h] [xbp-70h]

  v12 = objc_retain(a3);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v15 = objc_retain(a7);
  if ( v13 && objc_msgSend(v13, "mode") == (void *)3 )
  {
    v16 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "cacheKey"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:](v16, "resultForDomain:", v17));
    objc_release(v17);
    objc_release(v16);
    if ( v18 && ((unsigned int)objc_msgSend(v18, "isExpired") & 1) == 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "lookupHost"));
        v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "resolver"));
        -[DLWLogger log:format:](v29, "log:format:", 3, CFSTR("dns query use cache ech for %@: %@"), v30, v31);
        objc_release(v31);
        objc_release(v30);
        objc_release(v29);
      }
      -[DLWDNSTunnel resolve:options:callbackQueue:block:](
        self,
        "resolve:options:callbackQueue:block:",
        v12,
        a4,
        v14,
        v15);
    }
    else
    {
      v20 = (void *)objc_opt_new(&OBJC_CLASS___DLWDNSLookupResultCollector, v19);
      objc_msgSend(v20, "setPreferIPv6:", -[DLWDNSTunnel preferIPv6](self, "preferIPv6"));
      v21 = dispatch_group_create();
      dispatch_group_enter(v21);
      v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
      v38[0] = _NSConcreteStackBlock;
      v38[1] = 3254779904LL;
      v38[2] = sub_1000E0A7C;
      v38[3] = &unk_1007197E8;
      v23 = objc_retain(v20);
      v39 = v23;
      v24 = objc_retain(v21);
      v40 = v24;
      -[DLWDNSTunnel resolve:options:callbackQueue:block:](
        self,
        "resolve:options:callbackQueue:block:",
        v12,
        a4,
        v22,
        v38);
      objc_release(v22);
      dispatch_group_enter(v24);
      v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
      v36[0] = _NSConcreteStackBlock;
      v36[1] = 3254779904LL;
      v36[2] = sub_1000E0AD0;
      v36[3] = &unk_10071B468;
      v37 = v24;
      v26 = objc_retain(v24);
      -[DLWDNSTunnel resolveECH:options:callbackQueue:block:](
        self,
        "resolveECH:options:callbackQueue:block:",
        v13,
        1,
        v25,
        v36);
      objc_release(v25);
      v27 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000E0AD8;
      block[3] = &unk_1007187A0;
      block[4] = self;
      v35 = objc_retain(v15);
      v33 = objc_retain(v14);
      v34 = v23;
      v28 = objc_retain(v23);
      dispatch_group_notify(v26, (dispatch_queue_t)v27, block);
      objc_release(v27);
      objc_release(v34);
      objc_release(v33);
      objc_release(v35);
      objc_release(v37);
      objc_release(v40);
      objc_release(v39);
      objc_release(v28);
      objc_release(v26);
    }
    objc_release(v18);
  }
  else
  {
    -[DLWDNSTunnel resolve:options:callbackQueue:block:](
      self,
      "resolve:options:callbackQueue:block:",
      v12,
      a4,
      v14,
      v15);
  }
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
}