// -[DLWTestTunnel setupTimer] @ 0x1000d64d4 size=0xb0
void __cdecl -[DLWTestTunnel setupTimer](DLWTestTunnel *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  OS_dispatch_queue *v4; // x21
  DLWDispatchTimer *v5; // x20
  _QWORD v6[5]; // [xsp+8h] [xbp-48h] BYREF

  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTestTunnel queue](self, "queue"));
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1000D6584;
  v6[3] = &unk_100718448;
  v6[4] = self;
  v5 = -[DLWDispatchTimer initWithQueue:eventHandler:](v3, "initWithQueue:eventHandler:", v4, v6);
  -[DLWTestTunnel setTimer:](self, "setTimer:", v5);
  objc_release(v5);
  objc_release(v4);
}