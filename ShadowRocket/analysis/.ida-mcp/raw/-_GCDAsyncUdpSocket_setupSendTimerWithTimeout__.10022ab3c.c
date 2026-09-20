// -[GCDAsyncUdpSocket setupSendTimerWithTimeout:] @ 0x10022ab3c
void __cdecl -[GCDAsyncUdpSocket setupSendTimerWithTimeout:](GCDAsyncUdpSocket *self, SEL a2, double a3)
{
  OS_dispatch_source *v5; // x0
  OS_dispatch_source *sendTimer; // x8
  OS_dispatch_source *v7; // x0
  dispatch_time_t v8; // x0
  _QWORD handler[5]; // [xsp+8h] [xbp-48h] BYREF

  v5 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_timer,
                               0,
                               0,
                               (dispatch_queue_t)self->socketQueue);
  sendTimer = self->sendTimer;
  self->sendTimer = v5;
  objc_release(sendTimer);
  v7 = self->sendTimer;
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_10022AC04;
  handler[3] = &unk_100718448;
  handler[4] = self;
  dispatch_source_set_event_handler((dispatch_source_t)v7, handler);
  v8 = dispatch_time(0, (__int64)(a3 * 1000000000.0));
  dispatch_source_set_timer((dispatch_source_t)self->sendTimer, v8, 0xFFFFFFFFFFFFFFFFLL, 0);
  dispatch_resume((dispatch_object_t)self->sendTimer);
}
