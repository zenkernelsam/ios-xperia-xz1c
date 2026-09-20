// -[DLWHysteriaSession setupTimer] @ 0x1001a1128 size=0x2e8
void __cdecl -[DLWHysteriaSession setupTimer](DLWHysteriaSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x21
  OS_dispatch_queue *v4; // x20
  DLWDispatchTimer *v5; // x21
  DLWDispatchTimer *v6; // x21
  OS_dispatch_queue *v7; // x20
  DLWDispatchTimer *v8; // x21
  DLWServer *v9; // x20
  DLWDispatchTimer *v10; // x21
  OS_dispatch_queue *v11; // x20
  DLWDispatchTimer *v12; // x21
  DLWDispatchTimer *v13; // x20
  DLWDispatchTimer *v14; // x21
  OS_dispatch_queue *v15; // x20
  DLWDispatchTimer *v16; // x21
  DLWDispatchTimer *v17; // x19
  _QWORD v18[4]; // [xsp+8h] [xbp-108h] BYREF
  id v19; // [xsp+28h] [xbp-E8h] BYREF
  _QWORD v20[4]; // [xsp+30h] [xbp-E0h] BYREF
  id v21; // [xsp+50h] [xbp-C0h] BYREF
  _QWORD v22[4]; // [xsp+58h] [xbp-B8h] BYREF
  id v23; // [xsp+78h] [xbp-98h] BYREF
  _QWORD v24[4]; // [xsp+80h] [xbp-90h] BYREF
  id v25; // [xsp+A0h] [xbp-70h] BYREF
  id location; // [xsp+A8h] [xbp-68h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v24[0] = _NSConcreteStackBlock;
  v24[1] = 3254779904LL;
  v24[2] = sub_1001A1470;
  v24[3] = &unk_100718478;
  objc_copyWeak(&v25, &location);
  v5 = -[DLWDispatchTimer initWithQueue:eventHandler:](v3, "initWithQueue:eventHandler:", v4, v24);
  -[DLWHysteriaSession setFlushTimer:](self, "setFlushTimer:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v22[0] = _NSConcreteStackBlock;
  v22[1] = 3254779904LL;
  v22[2] = sub_1001A15A4;
  v22[3] = &unk_100718478;
  objc_copyWeak(&v23, &location);
  v8 = -[DLWDispatchTimer initWithQueue:eventHandler:](v6, "initWithQueue:eventHandler:", v7, v22);
  -[DLWHysteriaSession setAdjustTimer:](self, "setAdjustTimer:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  LODWORD(v8) = -[DLWServer hasMultiPort](v9, "hasMultiPort");
  objc_release(v9);
  if ( (_DWORD)v8 )
  {
    v10 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_1001A16F0;
    v20[3] = &unk_100718478;
    objc_copyWeak(&v21, &location);
    v12 = -[DLWDispatchTimer initWithQueue:eventHandler:](v10, "initWithQueue:eventHandler:", v11, v20);
    -[DLWHysteriaSession setHopTimer:](self, "setHopTimer:", v12);
    objc_release(v12);
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession hopTimer](self, "hopTimer"));
    -[DLWDispatchTimer repeatInterval:](v13, "repeatInterval:", 30000000000LL);
    objc_release(v13);
    objc_destroyWeak(&v21);
  }
  v14 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v18[0] = _NSConcreteStackBlock;
  v18[1] = 3254779904LL;
  v18[2] = sub_1001A17C0;
  v18[3] = &unk_100718478;
  objc_copyWeak(&v19, &location);
  v16 = -[DLWDispatchTimer initWithQueue:eventHandler:](v14, "initWithQueue:eventHandler:", v15, v18);
  -[DLWHysteriaSession setHandshakeTimer:](self, "setHandshakeTimer:", v16);
  objc_release(v16);
  objc_release(v15);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession handshakeTimer](self, "handshakeTimer"));
  -[DLWDispatchTimer startAfter:](v17, "startAfter:", 2000000000);
  objc_release(v17);
  objc_destroyWeak(&v19);
  objc_destroyWeak(&v23);
  objc_destroyWeak(&v25);
  objc_destroyWeak(&location);
}