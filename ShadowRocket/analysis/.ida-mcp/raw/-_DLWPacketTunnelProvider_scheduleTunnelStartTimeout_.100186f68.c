// -[DLWPacketTunnelProvider scheduleTunnelStartTimeout] @ 0x100186f68 size=0x160
void __cdecl -[DLWPacketTunnelProvider scheduleTunnelStartTimeout](DLWPacketTunnelProvider *self, SEL a2)
{
  id inited; // x0
  __int64 v4; // x1
  NSObject *v5; // x20
  dispatch_source_t v6; // x21
  OS_dispatch_source *v7; // x20
  dispatch_time_t v8; // x0
  OS_dispatch_source *v9; // x20
  OS_dispatch_source *v10; // x19
  void **v11; // [xsp+0h] [xbp-50h] BYREF
  __int64 v12; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v13)(); // [xsp+10h] [xbp-40h]
  void *v14; // [xsp+18h] [xbp-38h]
  id v15; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  -[DLWPacketTunnelProvider cancelTunnelStartTimeout](self, "cancelTunnelStartTimeout");
  inited = objc_initWeak(&location, self);
  v5 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_100185E1C(inited, v4));
  v6 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v5);
  -[DLWPacketTunnelProvider setTunnelStartTimeoutTimer:](self, "setTunnelStartTimeoutTimer:", v6);
  objc_release(v6);
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider tunnelStartTimeoutTimer](self, "tunnelStartTimeoutTimer"));
  v8 = dispatch_time(0, 15000000000LL);
  dispatch_source_set_timer((dispatch_source_t)v7, v8, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider tunnelStartTimeoutTimer](self, "tunnelStartTimeoutTimer"));
  v11 = _NSConcreteStackBlock;
  v12 = 3254779904LL;
  v13 = sub_1001870EC;
  v14 = &unk_100718478;
  objc_copyWeak(&v15, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v9, &v11);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider tunnelStartTimeoutTimer](self, "tunnelStartTimeoutTimer", v11, v12, v13, v14));
  dispatch_resume((dispatch_object_t)v10);
  objc_release(v10);
  objc_destroyWeak(&v15);
  objc_destroyWeak(&location);
}