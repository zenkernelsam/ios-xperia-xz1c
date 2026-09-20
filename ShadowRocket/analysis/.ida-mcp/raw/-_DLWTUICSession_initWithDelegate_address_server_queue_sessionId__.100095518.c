// -[DLWTUICSession initWithDelegate:address:server:queue:sessionId:] @ 0x100095518 size=0x2bc
DLWTUICSession *__cdecl -[DLWTUICSession initWithDelegate:address:server:queue:sessionId:](
        DLWTUICSession *self,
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
  id v16; // x23
  DLWTUICSession *v17; // x0
  DLWTUICSession *v18; // x24
  __int64 v19; // x1
  void *v20; // x25
  __int64 v21; // x1
  void *v22; // x25
  __int64 v23; // x1
  __int64 v24; // x0
  NSMutableArray *writeQueue; // x8
  __int64 v26; // x1
  __int64 v27; // x0
  NSMutableArray *ackQueue; // x8
  GCDAsyncSocketPreBuffer *v29; // x0
  GCDAsyncSocketPreBuffer *readBuffer; // x8
  void *v31; // x25
  unsigned int v32; // w26
  void *v33; // x25
  __int64 v34; // x2
  NSObject *v35; // x25
  _QWORD v37[4]; // [xsp+0h] [xbp-80h] BYREF
  id v38; // [xsp+20h] [xbp-60h] BYREF
  id location; // [xsp+28h] [xbp-58h] BYREF
  objc_super v40; // [xsp+30h] [xbp-50h] BYREF

  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retain(a5);
  v15 = objc_retain(a6);
  v16 = objc_retain(a7);
  v40.receiver = self;
  v40.super_class = (Class)&OBJC_CLASS___DLWTUICSession;
  v17 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v40,
          "initWithDelegate:address:server:queue:sessionId:",
          v12,
          v13,
          v14,
          v15,
          v16);
  v18 = v17;
  if ( v17 )
  {
    -[DLWTUICSession setDatagramId:](v17, "setDatagramId:", -1);
    -[DLWTUICSession setAuthenticateStreamId:](v18, "setAuthenticateStreamId:", -1);
    -[DLWTUICSession setQuicVersion:](v18, "setQuicVersion:", 1);
    v20 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v19);
    -[DLWTUICSession setMap:](v18, "setMap:", v20);
    objc_release(v20);
    v22 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v21);
    -[DLWTUICSession setSmap:](v18, "setSmap:", v22);
    objc_release(v22);
    v24 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v23);
    writeQueue = v18->writeQueue;
    v18->writeQueue = (NSMutableArray *)v24;
    objc_release(writeQueue);
    v27 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v26);
    ackQueue = v18->ackQueue;
    v18->ackQueue = (NSMutableArray *)v27;
    objc_release(ackQueue);
    v29 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            0xFFFF);
    readBuffer = v18->readBuffer;
    v18->readBuffer = v29;
    objc_release(readBuffer);
    v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "type"));
    v32 = (unsigned int)objc_msgSend(v31, "isEqualToString:", CFSTR("Juicity"));
    objc_release(v31);
    if ( v32 )
    {
      -[DLWTUICSession setVersion:](v18, "setVersion:", 0);
    }
    else
    {
      v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "user"));
      if ( objc_msgSend(v33, "length") == (void *)36 )
        v34 = 5;
      else
        v34 = 4;
      -[DLWTUICSession setVersion:](v18, "setVersion:", v34);
      objc_release(v33);
    }
    objc_initWeak(&location, v18);
    v35 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](v18, "queue"));
    v37[0] = _NSConcreteStackBlock;
    v37[1] = 3254779904LL;
    v37[2] = sub_1000957E8;
    v37[3] = &unk_100718478;
    objc_copyWeak(&v38, &location);
    dispatch_async(v35, v37);
    objc_release(v35);
    objc_destroyWeak(&v38);
    objc_destroyWeak(&location);
  }
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v18;
}