// -[DLWWireguardSocket setupTimer] @ 0x10002e76c
void __cdecl -[DLWWireguardSocket setupTimer](DLWWireguardSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x21
  OS_dispatch_queue *v4; // x20
  DLWDispatchTimer *v5; // x21
  DLWDispatchTimer *v6; // x21
  OS_dispatch_queue *v7; // x20
  DLWDispatchTimer *v8; // x21
  DLWDispatchTimer *v9; // x20
  DLWDispatchTimer *v10; // x21
  OS_dispatch_queue *v11; // x20
  DLWDispatchTimer *v12; // x21
  void **v13; // [xsp+0h] [xbp-D0h] BYREF
  __int64 v14; // [xsp+8h] [xbp-C8h]
  __int64 (__fastcall *v15)(); // [xsp+10h] [xbp-C0h]
  void *v16; // [xsp+18h] [xbp-B8h]
  id v17; // [xsp+20h] [xbp-B0h] BYREF
  _QWORD v18[4]; // [xsp+28h] [xbp-A8h] BYREF
  id v19; // [xsp+48h] [xbp-88h] BYREF
  _QWORD v20[4]; // [xsp+50h] [xbp-80h] BYREF
  id v21; // [xsp+70h] [xbp-60h] BYREF
  id location; // [xsp+78h] [xbp-58h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v20[0] = _NSConcreteStackBlock;
  v20[1] = 3254779904LL;
  v20[2] = sub_10002E9D4;
  v20[3] = &unk_100718478;
  objc_copyWeak(&v21, &location);
  v5 = -[DLWDispatchTimer initWithQueue:eventHandler:](v3, "initWithQueue:eventHandler:", v4, v20);
  -[DLWWireguardSocket setTickTimer:](self, "setTickTimer:", v5);
  objc_release(v5);
  objc_release(v4);
  -[DLWWireguardSocket scheduleNextTickPacket](self, "scheduleNextTickPacket");
  v6 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v18[0] = _NSConcreteStackBlock;
  v18[1] = 3254779904LL;
  v18[2] = sub_10002EA1C;
  v18[3] = &unk_100718478;
  objc_copyWeak(&v19, &location);
  v8 = -[DLWDispatchTimer initWithQueue:eventHandler:](v6, "initWithQueue:eventHandler:", v7, v18);
  -[DLWWireguardSocket setIdleTimer:](self, "setIdleTimer:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket idleTimer](self, "idleTimer"));
  -[DLWDispatchTimer startAfter:](v9, "startAfter:", 30000000000LL);
  objc_release(v9);
  v10 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v13 = _NSConcreteStackBlock;
  v14 = 3254779904LL;
  v15 = sub_10002EAB0;
  v16 = &unk_100718478;
  objc_copyWeak(&v17, &location);
  v12 = -[DLWDispatchTimer initWithQueue:eventHandler:](v10, "initWithQueue:eventHandler:", v11, &v13);
  -[DLWWireguardSocket setHandshakeTimer:](self, "setHandshakeTimer:", v12, v13, v14, v15, v16);
  objc_release(v12);
  objc_release(v11);
  objc_destroyWeak(&v17);
  objc_destroyWeak(&v19);
  objc_destroyWeak(&v21);
  objc_destroyWeak(&location);
}
