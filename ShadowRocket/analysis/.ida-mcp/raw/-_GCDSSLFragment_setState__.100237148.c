// -[GCDSSLFragment setState:] @ 0x100237148
void __cdecl -[GCDSSLFragment setState:](GCDSSLFragment *self, SEL a2, int a3)
{
  void *v3; // x29
  void *v4; // x30
  OS_dispatch_source *timer; // x19
  OS_dispatch_source *v7; // x0
  dispatch_time_t v8; // x0
  NSObject *queue; // x21
  id v10; // x0
  OS_dispatch_source *v11; // x0
  OS_dispatch_source *v12; // x8
  OS_dispatch_source *v13; // x21
  dispatch_time_t v14; // x0
  void **v15; // [xsp+0h] [xbp-70h] BYREF
  __int64 v16; // [xsp+8h] [xbp-68h]
  __int64 (__fastcall *v17)(); // [xsp+10h] [xbp-60h]
  void *v18; // [xsp+18h] [xbp-58h]
  id v19; // [xsp+20h] [xbp-50h] BYREF
  id location[9]; // [xsp+28h] [xbp-48h] BYREF

  if ( !self->_fragToWrite )
  {
    location[7] = v3;
    location[8] = v4;
    self->_state = a3;
    timer = self->_timer;
    if ( timer )
    {
      v7 = objc_retain(timer);
      v8 = dispatch_time(0, 1000000LL * (unsigned int)-[GCDSSLFragment randomInterval](self, "randomInterval"));
      dispatch_source_set_timer((dispatch_source_t)self->_timer, v8, 0xFFFFFFFFFFFFFFFFLL, 0);
    }
    else
    {
      queue = (NSObject *)self->_queue;
      v10 = objc_retain(0);
      v11 = (OS_dispatch_source *)dispatch_source_create(
                                    (dispatch_source_type_t)&_dispatch_source_type_timer,
                                    0,
                                    0,
                                    queue);
      v12 = self->_timer;
      self->_timer = v11;
      objc_release(v12);
      objc_initWeak(location, self);
      v13 = self->_timer;
      v15 = _NSConcreteStackBlock;
      v16 = 3254779904LL;
      v17 = sub_1002372A4;
      v18 = &unk_100718478;
      objc_copyWeak(&v19, location);
      dispatch_source_set_event_handler((dispatch_source_t)v13, &v15);
      objc_destroyWeak(&v19);
      objc_destroyWeak(location);
      v14 = dispatch_time(
              0,
              1000000LL * (unsigned int)-[GCDSSLFragment randomInterval](self, "randomInterval", v15, v16, v17, v18));
      dispatch_source_set_timer((dispatch_source_t)self->_timer, v14, 0xFFFFFFFFFFFFFFFFLL, 0);
      dispatch_resume((dispatch_object_t)self->_timer);
    }
    objc_release(timer);
  }
}
