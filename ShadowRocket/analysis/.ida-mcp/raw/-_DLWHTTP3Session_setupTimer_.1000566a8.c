// -[DLWHTTP3Session setupTimer] @ 0x1000566a8 size=0x16c
void __cdecl -[DLWHTTP3Session setupTimer](DLWHTTP3Session *self, SEL a2)
{
  DLWDispatchTimer *v3; // x21
  OS_dispatch_queue *v4; // x20
  DLWDispatchTimer *v5; // x21
  DLWDispatchTimer *v6; // x21
  OS_dispatch_queue *v7; // x20
  DLWDispatchTimer *v8; // x21
  _QWORD v9[4]; // [xsp+8h] [xbp-A8h] BYREF
  id v10; // [xsp+28h] [xbp-88h] BYREF
  _QWORD v11[4]; // [xsp+30h] [xbp-80h] BYREF
  id v12; // [xsp+50h] [xbp-60h] BYREF
  id location; // [xsp+58h] [xbp-58h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_10005684C;
  v11[3] = &unk_100718478;
  objc_copyWeak(&v12, &location);
  v5 = -[DLWDispatchTimer initWithQueue:eventHandler:](v3, "initWithQueue:eventHandler:", v4, v11);
  -[DLWHTTP3Session setFlushTimer:](self, "setFlushTimer:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_100056964;
  v9[3] = &unk_100718478;
  objc_copyWeak(&v10, &location);
  v8 = -[DLWDispatchTimer initWithQueue:eventHandler:](v6, "initWithQueue:eventHandler:", v7, v9);
  -[DLWHTTP3Session setAdjustTimer:](self, "setAdjustTimer:", v8);
  objc_release(v8);
  objc_release(v7);
  objc_destroyWeak(&v10);
  objc_destroyWeak(&v12);
  objc_destroyWeak(&location);
}