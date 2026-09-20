// -[GCDAsyncSocket startConnectTimeout:] @ 0x100215b6c
void __cdecl -[GCDAsyncSocket startConnectTimeout:](GCDAsyncSocket *self, SEL a2, double a3)
{
  __int64 v3; // x29
  __int64 v4; // x30
  __int64 v5; // d8
  __int64 v6; // d9
  OS_dispatch_source *v9; // x0
  OS_dispatch_source *connectTimer; // x8
  GCDAsyncSocket *v11; // x0
  OS_dispatch_source *v12; // x20
  GCDAsyncSocket *v13; // x21
  dispatch_time_t v14; // x0
  _QWORD handler[4]; // [xsp+8h] [xbp-68h] BYREF
  id v16; // [xsp+28h] [xbp-48h]
  __int64 v17; // [xsp+30h] [xbp-40h]
  __int64 v18; // [xsp+38h] [xbp-38h]
  __int64 v19; // [xsp+60h] [xbp-10h]
  __int64 v20; // [xsp+68h] [xbp-8h]

  if ( a3 >= 0.0 )
  {
    v17 = v6;
    v18 = v5;
    v19 = v3;
    v20 = v4;
    v9 = (OS_dispatch_source *)dispatch_source_create(
                                 (dispatch_source_type_t)&_dispatch_source_type_timer,
                                 0,
                                 0,
                                 (dispatch_queue_t)self->socketQueue);
    connectTimer = self->connectTimer;
    self->connectTimer = v9;
    objc_release(connectTimer);
    v11 = objc_retain(self);
    v12 = self->connectTimer;
    handler[0] = _NSConcreteStackBlock;
    handler[1] = 3254779904LL;
    handler[2] = sub_100215C6C;
    handler[3] = &unk_100718448;
    v16 = v11;
    v13 = objc_retain(v11);
    dispatch_source_set_event_handler((dispatch_source_t)v12, handler);
    v14 = dispatch_time(0, (__int64)(a3 * 1000000000.0));
    dispatch_source_set_timer((dispatch_source_t)self->connectTimer, v14, 0xFFFFFFFFFFFFFFFFLL, 0x5F5E100u);
    dispatch_resume((dispatch_object_t)self->connectTimer);
    objc_release(v16);
    objc_release(v13);
  }
}
