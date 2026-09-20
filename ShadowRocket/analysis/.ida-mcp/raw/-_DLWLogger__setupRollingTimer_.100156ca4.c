// -[DLWLogger _setupRollingTimer] @ 0x100156ca4
void __cdecl -[DLWLogger _setupRollingTimer](DLWLogger *self, SEL a2)
{
  OS_dispatch_source *rollingTimer; // x0
  OS_dispatch_source *v4; // x0
  OS_dispatch_source *v5; // x0
  OS_dispatch_source *v6; // x8
  OS_dispatch_source *v7; // x20
  void **v8; // [xsp+0h] [xbp-50h] BYREF
  __int64 v9; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v10)(); // [xsp+10h] [xbp-40h]
  void *v11; // [xsp+18h] [xbp-38h]
  id v12; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  rollingTimer = self->_rollingTimer;
  if ( rollingTimer )
  {
    dispatch_source_cancel((dispatch_source_t)rollingTimer);
    v4 = self->_rollingTimer;
    self->_rollingTimer = 0;
    objc_release(v4);
  }
  objc_initWeak(&location, self);
  v5 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_timer,
                               0,
                               0,
                               (dispatch_queue_t)self->_queue);
  v6 = self->_rollingTimer;
  self->_rollingTimer = v5;
  objc_release(v6);
  v7 = self->_rollingTimer;
  if ( v7 )
  {
    v8 = _NSConcreteStackBlock;
    v9 = 3254779904LL;
    v10 = sub_100156DC0;
    v11 = &unk_100718478;
    objc_copyWeak(&v12, &location);
    dispatch_source_set_event_handler((dispatch_source_t)v7, &v8);
    -[DLWLogger _scheduleTimer](self, "_scheduleTimer", v8, v9, v10, v11);
    dispatch_resume((dispatch_object_t)self->_rollingTimer);
    objc_destroyWeak(&v12);
  }
  else
  {
    NSLog(&CFSTR("DLWLogger: Failed to create rolling timer.").isa);
  }
  objc_destroyWeak(&location);
}
