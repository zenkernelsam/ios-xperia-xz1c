// -[DLWLwipSocket startConnectTimeout:] @ 0x100010ec4
void __cdecl -[DLWLwipSocket startConnectTimeout:](DLWLwipSocket *self, SEL a2, double a3)
{
  void *v3; // x29
  void *v4; // x30
  void *v5; // d8
  void *v6; // d9
  OS_dispatch_source *connectTimer; // x0
  OS_dispatch_source *v10; // x0
  OS_dispatch_source *v11; // x0
  OS_dispatch_source *v12; // x8
  OS_dispatch_source *v13; // x20
  dispatch_time_t v14; // x0
  _QWORD v15[4]; // [xsp+0h] [xbp-70h] BYREF
  id v16; // [xsp+20h] [xbp-50h] BYREF
  id location[9]; // [xsp+28h] [xbp-48h] BYREF

  if ( a3 >= 0.0 )
  {
    location[1] = v6;
    location[2] = v5;
    location[7] = v3;
    location[8] = v4;
    connectTimer = self->connectTimer;
    if ( connectTimer )
    {
      dispatch_source_cancel((dispatch_source_t)connectTimer);
      v10 = self->connectTimer;
      self->connectTimer = 0;
      objc_release(v10);
    }
    v11 = (OS_dispatch_source *)dispatch_source_create(
                                  (dispatch_source_type_t)&_dispatch_source_type_timer,
                                  0,
                                  0,
                                  (dispatch_queue_t)self->socketQueue);
    v12 = self->connectTimer;
    self->connectTimer = v11;
    objc_release(v12);
    objc_initWeak(location, self);
    v13 = self->connectTimer;
    v15[0] = _NSConcreteStackBlock;
    v15[1] = 3254779904LL;
    v15[2] = sub_100010FE4;
    v15[3] = &unk_100718478;
    objc_copyWeak(&v16, location);
    dispatch_source_set_event_handler((dispatch_source_t)v13, v15);
    v14 = dispatch_time(0, (__int64)(a3 * 1000000000.0));
    dispatch_source_set_timer((dispatch_source_t)self->connectTimer, v14, 0xFFFFFFFFFFFFFFFFLL, 0x5F5E100u);
    dispatch_resume((dispatch_object_t)self->connectTimer);
    objc_destroyWeak(&v16);
    objc_destroyWeak(location);
  }
}
