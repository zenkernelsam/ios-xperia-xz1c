// -[DLWOpenConnectSocket setupTimer] @ 0x10011fe2c
void __cdecl -[DLWOpenConnectSocket setupTimer](DLWOpenConnectSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x21
  OS_dispatch_queue *v4; // x20
  DLWDispatchTimer *v5; // x21
  DLWDispatchTimer *v6; // x20
  DLWDispatchTimer *v7; // x21
  OS_dispatch_queue *v8; // x20
  DLWDispatchTimer *v9; // x21
  DLWDispatchTimer *v10; // x20
  _QWORD v11[4]; // [xsp+8h] [xbp-A8h] BYREF
  id v12; // [xsp+28h] [xbp-88h] BYREF
  _QWORD v13[4]; // [xsp+30h] [xbp-80h] BYREF
  id v14; // [xsp+50h] [xbp-60h] BYREF
  id location; // [xsp+58h] [xbp-58h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_10012003C;
  v13[3] = &unk_100718478;
  objc_copyWeak(&v14, &location);
  v5 = -[DLWDispatchTimer initWithQueue:eventHandler:](v3, "initWithQueue:eventHandler:", v4, v13);
  -[DLWOpenConnectSocket setKeepaliveTimer:](self, "setKeepaliveTimer:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket keepaliveTimer](self, "keepaliveTimer"));
  -[DLWDispatchTimer repeatInterval:](
    v6,
    "repeatInterval:",
    1000000000LL * (unsigned int)-[DLWOpenConnectSocket cstpKeepalive](self, "cstpKeepalive"));
  objc_release(v6);
  v7 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_10012008C;
  v11[3] = &unk_100718478;
  objc_copyWeak(&v12, &location);
  v9 = -[DLWDispatchTimer initWithQueue:eventHandler:](v7, "initWithQueue:eventHandler:", v8, v11);
  -[DLWOpenConnectSocket setDpdTimer:](self, "setDpdTimer:", v9);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dpdTimer](self, "dpdTimer"));
  -[DLWDispatchTimer repeatInterval:](
    v10,
    "repeatInterval:",
    1000000000LL * (unsigned int)-[DLWOpenConnectSocket cstpDPD](self, "cstpDPD"));
  objc_release(v10);
  objc_destroyWeak(&v12);
  objc_destroyWeak(&v14);
  objc_destroyWeak(&location);
}
