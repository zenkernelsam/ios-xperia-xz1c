// -[DLWHTTP2Session startPingTimer] @ 0x1000ff368 size=0x118
void __cdecl -[DLWHTTP2Session startPingTimer](DLWHTTP2Session *self, SEL a2)
{
  DLWDispatchTimer *v3; // x21
  OS_dispatch_queue *v4; // x20
  DLWDispatchTimer *v5; // x21
  DLWDispatchTimer *v6; // x19
  _QWORD v7[4]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+28h] [xbp-38h] BYREF
  int v9; // [xsp+30h] [xbp-30h]
  id location; // [xsp+38h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  -[DLWHTTP2Session setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1000FF4A8;
  v7[3] = &unk_100719818;
  objc_copyWeak(&v8, &location);
  v9 = 24;
  v5 = -[DLWDispatchTimer initWithQueue:eventHandler:](v3, "initWithQueue:eventHandler:", v4, v7);
  -[DLWHTTP2Session setPingTimer:](self, "setPingTimer:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session pingTimer](self, "pingTimer"));
  -[DLWDispatchTimer repeatInterval:](v6, "repeatInterval:", 30000000000LL);
  objc_release(v6);
  objc_destroyWeak(&v8);
  objc_destroyWeak(&location);
}