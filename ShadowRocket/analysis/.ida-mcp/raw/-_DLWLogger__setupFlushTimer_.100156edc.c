// -[DLWLogger _setupFlushTimer] @ 0x100156edc
void __cdecl -[DLWLogger _setupFlushTimer](DLWLogger *self, SEL a2)
{
  OS_dispatch_source *flushTimer; // x0
  OS_dispatch_source *v4; // x0
  OS_dispatch_source *v5; // x0
  OS_dispatch_source *v6; // x8
  OS_dispatch_source *v7; // x20
  _QWORD v8[4]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  flushTimer = self->_flushTimer;
  if ( flushTimer )
  {
    if ( self->_flushScheduled )
    {
      -[DLWLogger _flushFile](self, "_flushFile");
      flushTimer = self->_flushTimer;
    }
    dispatch_source_cancel((dispatch_source_t)flushTimer);
    v4 = self->_flushTimer;
    self->_flushTimer = 0;
    objc_release(v4);
  }
  self->_flushScheduled = 0;
  v5 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_timer,
                               0,
                               0,
                               (dispatch_queue_t)self->_queue);
  v6 = self->_flushTimer;
  self->_flushTimer = v5;
  objc_release(v6);
  if ( self->_flushTimer )
  {
    objc_initWeak(&location, self);
    dispatch_source_set_timer((dispatch_source_t)self->_flushTimer, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
    v7 = self->_flushTimer;
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_100157000;
    v8[3] = &unk_100718478;
    objc_copyWeak(&v9, &location);
    dispatch_source_set_event_handler((dispatch_source_t)v7, v8);
    dispatch_resume((dispatch_object_t)self->_flushTimer);
    objc_destroyWeak(&v9);
    objc_destroyWeak(&location);
  }
  else
  {
    NSLog(&CFSTR("DLWLogger: Failed to create flush timer.").isa);
  }
}
