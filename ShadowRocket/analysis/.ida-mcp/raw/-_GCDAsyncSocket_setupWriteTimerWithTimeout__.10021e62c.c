// -[GCDAsyncSocket setupWriteTimerWithTimeout:] @ 0x10021e62c
void __cdecl -[GCDAsyncSocket setupWriteTimerWithTimeout:](GCDAsyncSocket *self, SEL a2, double a3)
{
  void *v3; // x29
  void *v4; // x30
  void *v5; // d8
  void *v6; // d9
  OS_dispatch_source *v9; // x0
  OS_dispatch_source *writeTimer; // x8
  OS_dispatch_source *v11; // x20
  dispatch_time_t v12; // x0
  _QWORD v13[4]; // [xsp+0h] [xbp-70h] BYREF
  id v14; // [xsp+20h] [xbp-50h] BYREF
  id location[9]; // [xsp+28h] [xbp-48h] BYREF

  if ( a3 >= 0.0 )
  {
    location[1] = v6;
    location[2] = v5;
    location[7] = v3;
    location[8] = v4;
    v9 = (OS_dispatch_source *)dispatch_source_create(
                                 (dispatch_source_type_t)&_dispatch_source_type_timer,
                                 0,
                                 0,
                                 (dispatch_queue_t)self->socketQueue);
    writeTimer = self->writeTimer;
    self->writeTimer = v9;
    objc_release(writeTimer);
    objc_initWeak(location, self);
    v11 = self->writeTimer;
    v13[0] = _NSConcreteStackBlock;
    v13[1] = 3254779904LL;
    v13[2] = sub_10021E734;
    v13[3] = &unk_100718478;
    objc_copyWeak(&v14, location);
    dispatch_source_set_event_handler((dispatch_source_t)v11, v13);
    v12 = dispatch_time(0, (__int64)(a3 * 1000000000.0));
    dispatch_source_set_timer((dispatch_source_t)self->writeTimer, v12, 0xFFFFFFFFFFFFFFFFLL, 0x5F5E100u);
    dispatch_resume((dispatch_object_t)self->writeTimer);
    objc_destroyWeak(&v14);
    objc_destroyWeak(location);
  }
}
