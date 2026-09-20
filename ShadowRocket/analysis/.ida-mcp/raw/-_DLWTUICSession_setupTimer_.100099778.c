// -[DLWTUICSession setupTimer] @ 0x100099778 size=0x23c
void __cdecl -[DLWTUICSession setupTimer](DLWTUICSession *self, SEL a2)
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
  DLWDispatchTimer *v13; // x19
  void **v14; // [xsp+0h] [xbp-D0h] BYREF
  __int64 v15; // [xsp+8h] [xbp-C8h]
  __int64 (__fastcall *v16)(); // [xsp+10h] [xbp-C0h]
  void *v17; // [xsp+18h] [xbp-B8h]
  id v18; // [xsp+20h] [xbp-B0h] BYREF
  _QWORD v19[4]; // [xsp+28h] [xbp-A8h] BYREF
  id v20; // [xsp+48h] [xbp-88h] BYREF
  _QWORD v21[4]; // [xsp+50h] [xbp-80h] BYREF
  id v22; // [xsp+70h] [xbp-60h] BYREF
  id location; // [xsp+78h] [xbp-58h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v21[0] = _NSConcreteStackBlock;
  v21[1] = 3254779904LL;
  v21[2] = sub_100099A04;
  v21[3] = &unk_100718478;
  objc_copyWeak(&v22, &location);
  v5 = -[DLWDispatchTimer initWithQueue:eventHandler:](v3, "initWithQueue:eventHandler:", v4, v21);
  -[DLWTUICSession setFlushTimer:](self, "setFlushTimer:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v19[0] = _NSConcreteStackBlock;
  v19[1] = 3254779904LL;
  v19[2] = sub_100099B08;
  v19[3] = &unk_100718478;
  objc_copyWeak(&v20, &location);
  v8 = -[DLWDispatchTimer initWithQueue:eventHandler:](v6, "initWithQueue:eventHandler:", v7, v19);
  -[DLWTUICSession setAdjustTimer:](self, "setAdjustTimer:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  LODWORD(v8) = -[DLWServer hasMultiPort](v9, "hasMultiPort");
  objc_release(v9);
  if ( (_DWORD)v8 )
  {
    v10 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    v14 = _NSConcreteStackBlock;
    v15 = 3254779904LL;
    v16 = sub_100099C74;
    v17 = &unk_100718478;
    objc_copyWeak(&v18, &location);
    v12 = -[DLWDispatchTimer initWithQueue:eventHandler:](v10, "initWithQueue:eventHandler:", v11, &v14);
    -[DLWTUICSession setHopTimer:](self, "setHopTimer:", v12, v14, v15, v16, v17);
    objc_release(v12);
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession hopTimer](self, "hopTimer"));
    -[DLWDispatchTimer repeatInterval:](v13, "repeatInterval:", 30000000000LL);
    objc_release(v13);
    objc_destroyWeak(&v18);
  }
  objc_destroyWeak(&v20);
  objc_destroyWeak(&v22);
  objc_destroyWeak(&location);
}