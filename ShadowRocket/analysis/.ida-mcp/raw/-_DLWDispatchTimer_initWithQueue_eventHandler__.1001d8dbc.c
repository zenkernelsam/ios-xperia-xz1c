// -[DLWDispatchTimer initWithQueue:eventHandler:] @ 0x1001d8dbc
DLWDispatchTimer *__cdecl -[DLWDispatchTimer initWithQueue:eventHandler:](DLWDispatchTimer *self, SEL a2, id a3, id a4)
{
  NSObject *v7; // x19
  id v8; // x20
  DLWDispatchTimer *v9; // x0
  DLWDispatchTimer *v10; // x21
  void *v11; // x0
  id eventHandler; // x8
  dispatch_source_t v13; // x0
  OS_dispatch_source *timer; // x8
  NSObject *v15; // x22
  _QWORD v17[4]; // [xsp+0h] [xbp-70h] BYREF
  id v18; // [xsp+20h] [xbp-50h] BYREF
  id location; // [xsp+28h] [xbp-48h] BYREF
  objc_super v20; // [xsp+30h] [xbp-40h] BYREF

  v7 = (NSObject *)objc_retain(a3);
  v8 = objc_retain(a4);
  v20.receiver = self;
  v20.super_class = (Class)&OBJC_CLASS___DLWDispatchTimer;
  v9 = -[DLWDispatchTimer init](&v20, "init");
  v10 = v9;
  if ( v9 )
  {
    objc_storeStrong((id *)&v9->_queue, a3);
    v11 = objc_msgSend(v8, "copy");
    eventHandler = v10->_eventHandler;
    v10->_eventHandler = v11;
    objc_release(eventHandler);
    v13 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v7);
    timer = v10->_timer;
    v10->_timer = (OS_dispatch_source *)v13;
    objc_release(timer);
    dispatch_source_set_timer((dispatch_source_t)v10->_timer, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
    objc_initWeak(&location, v10);
    v15 = (NSObject *)v10->_timer;
    v17[0] = _NSConcreteStackBlock;
    v17[1] = 3254779904LL;
    v17[2] = sub_1001D8F18;
    v17[3] = &unk_100718478;
    objc_copyWeak(&v18, &location);
    dispatch_source_set_event_handler(v15, v17);
    dispatch_resume((dispatch_object_t)v10->_timer);
    objc_destroyWeak(&v18);
    objc_destroyWeak(&location);
  }
  objc_release(v8);
  objc_release(v7);
  return v10;
}
