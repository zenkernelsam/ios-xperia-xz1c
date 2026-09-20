// -[DLWDoqSocket setupTimer] @ 0x1001cf74c size=0x200
void __cdecl -[DLWDoqSocket setupTimer](DLWDoqSocket *self, SEL a2)
{
  DLWLogger *v3; // x20
  id v4; // x21
  DLWDoqSocket *v5; // x19
  DLWDispatchTimer *v6; // x20
  OS_dispatch_queue *v7; // x21
  DLWDoqSocket *v8; // x19
  DLWDispatchTimer *v9; // x20
  DLWDispatchTimer *v10; // x20
  OS_dispatch_queue *v11; // x21
  DLWDoqSocket *v12; // x19
  DLWDispatchTimer *v13; // x20
  DLWDispatchTimer *v14; // x20
  _QWORD v15[4]; // [xsp+10h] [xbp-90h] BYREF
  id v16; // [xsp+30h] [xbp-70h]
  _QWORD v17[4]; // [xsp+38h] [xbp-68h] BYREF
  id v18; // [xsp+58h] [xbp-48h]

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("dns over quic start timer => %@"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  -[DLWDoqSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v5 = objc_retain(self);
  v6 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](v5, "queue"));
  v17[0] = _NSConcreteStackBlock;
  v17[1] = 3254779904LL;
  v17[2] = sub_1001CF94C;
  v17[3] = &unk_100718448;
  v8 = objc_retain(v5);
  v18 = v8;
  v9 = -[DLWDispatchTimer initWithQueue:eventHandler:](v6, "initWithQueue:eventHandler:", v7, v17);
  -[DLWDoqSocket setFlushTimer:](v8, "setFlushTimer:", v9);
  objc_release(v9);
  objc_release(v7);
  v10 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](v8, "queue"));
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_1001CF9FC;
  v15[3] = &unk_100718448;
  v16 = v8;
  v12 = objc_retain(v8);
  v13 = -[DLWDispatchTimer initWithQueue:eventHandler:](v10, "initWithQueue:eventHandler:", v11, v15);
  -[DLWDoqSocket setHandshakeTimer:](v12, "setHandshakeTimer:", v13);
  objc_release(v13);
  objc_release(v11);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket handshakeTimer](v12, "handshakeTimer"));
  -[DLWDispatchTimer startAfter:](v14, "startAfter:", 2000000000);
  objc_release(v14);
  objc_release(v16);
  objc_release(v18);
  objc_release(v12);
}