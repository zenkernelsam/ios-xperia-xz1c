// -[DLWQuicSocket setupTimer] @ 0x10003e458
void __cdecl -[DLWQuicSocket setupTimer](DLWQuicSocket *self, SEL a2)
{
  OS_dispatch_source *quicTimer; // x0
  OS_dispatch_source *v4; // x0
  OS_dispatch_source *v5; // x0
  OS_dispatch_source *v6; // x8
  OS_dispatch_source *v7; // x20
  _QWORD v8[4]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  quicTimer = self->quicTimer;
  if ( quicTimer )
  {
    dispatch_source_set_event_handler((dispatch_source_t)quicTimer, 0);
    dispatch_source_cancel((dispatch_source_t)self->quicTimer);
    v4 = self->quicTimer;
    self->quicTimer = 0;
    objc_release(v4);
  }
  objc_initWeak(&location, self);
  v5 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_timer,
                               0,
                               0,
                               (dispatch_queue_t)self->socketQueue);
  v6 = self->quicTimer;
  self->quicTimer = v5;
  objc_release(v6);
  dispatch_source_set_timer((dispatch_source_t)self->quicTimer, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
  v7 = self->quicTimer;
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_10003E554;
  v8[3] = &unk_100718478;
  objc_copyWeak(&v9, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v7, v8);
  dispatch_resume((dispatch_object_t)self->quicTimer);
  objc_destroyWeak(&v9);
  objc_destroyWeak(&location);
}
