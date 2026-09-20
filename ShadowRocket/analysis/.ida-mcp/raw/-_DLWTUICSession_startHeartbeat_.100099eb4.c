// -[DLWTUICSession startHeartbeat] @ 0x100099eb4 size=0x110
void __cdecl -[DLWTUICSession startHeartbeat](DLWTUICSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x21
  OS_dispatch_queue *v4; // x20
  DLWDispatchTimer *v5; // x21
  DLWDispatchTimer *v6; // x19
  void **v7; // [xsp+0h] [xbp-50h] BYREF
  __int64 v8; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v9)(); // [xsp+10h] [xbp-40h]
  void *v10; // [xsp+18h] [xbp-38h]
  id v11; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v7 = _NSConcreteStackBlock;
  v8 = 3254779904LL;
  v9 = sub_100099FEC;
  v10 = &unk_100718478;
  objc_copyWeak(&v11, &location);
  v5 = -[DLWDispatchTimer initWithQueue:eventHandler:](v3, "initWithQueue:eventHandler:", v4, &v7);
  -[DLWTUICSession setHeartbeatTimer:](self, "setHeartbeatTimer:", v5, v7, v8, v9, v10);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession heartbeatTimer](self, "heartbeatTimer"));
  -[DLWDispatchTimer startAfter:interval:leeway:](
    v6,
    "startAfter:interval:leeway:",
    10000000000LL,
    10000000000LL,
    1000000000);
  objc_release(v6);
  objc_destroyWeak(&v11);
  objc_destroyWeak(&location);
}