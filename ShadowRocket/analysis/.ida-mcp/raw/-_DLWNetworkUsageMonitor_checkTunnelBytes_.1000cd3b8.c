// -[DLWNetworkUsageMonitor checkTunnelBytes] @ 0x1000cd3b8 size=0xe0
void __cdecl -[DLWNetworkUsageMonitor checkTunnelBytes](DLWNetworkUsageMonitor *self, SEL a2)
{
  OS_dispatch_source *v3; // x0
  OS_dispatch_source *timer; // x8
  OS_dispatch_source *v5; // x20
  _QWORD v6[4]; // [xsp+0h] [xbp-50h] BYREF
  id v7; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  v3 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_timer,
                               0,
                               0,
                               (dispatch_queue_t)self->queue);
  timer = self->timer;
  self->timer = v3;
  objc_release(timer);
  dispatch_source_set_timer((dispatch_source_t)self->timer, 0, 0x3B9ACA00u, 0x3B9ACA00u);
  v5 = self->timer;
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1000CD498;
  v6[3] = &unk_100718478;
  objc_copyWeak(&v7, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v5, v6);
  dispatch_resume((dispatch_object_t)self->timer);
  objc_destroyWeak(&v7);
  objc_destroyWeak(&location);
}