// -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:] @ 0x1000bb694 size=0x1e8
DLWMuxSession *__cdecl -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
        DLWMuxSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x21
  id v15; // x22
  id v16; // x24
  DLWMuxSession *v17; // x23
  NSMutableData *v18; // x0
  NSMutableData *address; // x8
  __int64 v20; // x1
  void *v21; // x25
  __int64 v22; // x1
  void *v23; // x25
  NSProcessInfo *v24; // x25
  unsigned __int8 v25; // w26
  __int64 v26; // x2
  objc_super v28; // [xsp+0h] [xbp-50h] BYREF

  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retain(a5);
  v15 = objc_retain(a6);
  v16 = objc_retain(a7);
  v28.receiver = self;
  v28.super_class = (Class)&OBJC_CLASS___DLWMuxSession;
  v17 = -[DLWMuxSession init](&v28, "init");
  if ( v17 )
  {
    v18 = (NSMutableData *)objc_msgSend(v13, "mutableCopy");
    address = v17->_address;
    v17->_address = v18;
    objc_release(address);
    objc_storeStrong((id *)&v17->_sessionId, a7);
    *(_OWORD *)&v17->_maxReuseTimes = xmmword_10055F460;
    -[DLWMuxSession setServer:](v17, "setServer:", v14);
    -[DLWMuxSession setDelegate:](v17, "setDelegate:", v12);
    -[DLWMuxSession setQueue:](v17, "setQueue:", v15);
    v21 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v20);
    -[DLWMuxSession setStreamIds:](v17, "setStreamIds:", v21);
    objc_release(v21);
    v23 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v22);
    -[DLWMuxSession setQueueStreamIds:](v17, "setQueueStreamIds:", v23);
    objc_release(v23);
    if ( (unsigned int)sub_10051E77C(2, 14, 0, 0)
      && (v24 = objc_retainAutoreleasedReturnValue(+[NSProcessInfo processInfo](&OBJC_CLASS___NSProcessInfo, "processInfo")),
          v25 = -[NSProcessInfo isiOSAppOnMac](v24, "isiOSAppOnMac"),
          objc_release(v24),
          (v25 & 1) != 0) )
    {
      v26 = 10485760;
    }
    else if ( (unsigned int)sub_10051E77C(2, 15, 0, 0) )
    {
      v26 = 0x200000;
    }
    else
    {
      v26 = 0x20000;
    }
    -[DLWMuxSession setWindow:](v17, "setWindow:", v26);
  }
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v17;
}