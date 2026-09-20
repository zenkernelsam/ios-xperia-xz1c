// -[DLWMuxSession addStream:] @ 0x1000bb87c size=0x26c
void __cdecl -[DLWMuxSession addStream:](DLWMuxSession *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableIndexSet *v5; // x21
  DLWLogger *v6; // x21
  NSString *v7; // x22
  void *v8; // x23
  NSMutableIndexSet *v9; // x20
  id v10; // x0
  NSMutableIndexSet *v11; // x21
  DLWLogger *v12; // x21
  NSString *v13; // x22
  void *v14; // x23
  NSMutableIndexSet *v15; // x24
  OS_dispatch_queue *v16; // x21
  _QWORD block[4]; // [xsp+20h] [xbp-60h] BYREF
  id v18; // [xsp+40h] [xbp-40h]
  DLWMuxSession *v19; // [xsp+48h] [xbp-38h]

  v4 = objc_retain(a3);
  -[DLWMuxSession suspendIdleTimer](self, "suspendIdleTimer");
  if ( -[DLWMuxSession handshaked](self, "handshaked") && -[DLWMuxSession writesPaused](self, "writesPaused") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
    -[NSMutableIndexSet addIndex:](v5, "addIndex:", (unsigned int)objc_msgSend(v4, "streamId"));
    objc_release(v5);
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      v8 = objc_msgSend(v4, "streamId");
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
      -[DLWLogger log:format:](
        v6,
        "log:format:",
        3,
        CFSTR("mux session <%@> add queue stream => %u total => %lu"),
        v7,
        v8,
        -[NSMutableIndexSet count](v9, "count"));
      objc_release(v9);
      objc_release(v7);
      v10 = v6;
LABEL_9:
      objc_release(v10);
    }
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
    -[NSMutableIndexSet addIndex:](v11, "addIndex:", (unsigned int)objc_msgSend(v4, "streamId"));
    objc_release(v11);
    if ( byte_100804E10 == 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      v14 = objc_msgSend(v4, "streamId");
      v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
      -[DLWLogger log:format:](
        v12,
        "log:format:",
        3,
        CFSTR("mux session <%@> add stream => %u total => %lu"),
        v13,
        v14,
        -[NSMutableIndexSet count](v15, "count"));
      objc_release(v15);
      objc_release(v13);
      objc_release(v12);
    }
    if ( -[DLWMuxSession handshaked](self, "handshaked") )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000BBAE8;
      block[3] = &unk_1007186A0;
      v18 = objc_retain(v4);
      v19 = self;
      dispatch_async((dispatch_queue_t)v16, block);
      objc_release(v16);
      v10 = v18;
      goto LABEL_9;
    }
  }
  objc_release(v4);
}