// -[DLWPacketTunnelProvider lookupWithCompletionHandler:] @ 0x10018975c size=0x17c
void __cdecl -[DLWPacketTunnelProvider lookupWithCompletionHandler:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x0
  __int64 v6; // x1
  NSObject *v7; // x21
  dispatch_source_t v8; // x22
  OS_dispatch_source *v9; // x21
  OS_dispatch_source *v10; // x21
  id v11; // x20
  OS_dispatch_source *v12; // x19
  _QWORD handler[4]; // [xsp+8h] [xbp-58h] BYREF
  id v14; // [xsp+28h] [xbp-38h]
  id v15; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  v5 = -[DLWPacketTunnelProvider cancelInterfaceReadyTimer](self, "cancelInterfaceReadyTimer");
  v7 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_100185E1C(v5, v6));
  v8 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v7);
  -[DLWPacketTunnelProvider setInterfaceReadyTimer:](self, "setInterfaceReadyTimer:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceReadyTimer](self, "interfaceReadyTimer"));
  dispatch_source_set_timer((dispatch_source_t)v9, 0, 0x3B9ACA00u, 0x989680u);
  objc_release(v9);
  objc_initWeak(&location, self);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceReadyTimer](self, "interfaceReadyTimer"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_1001898FC;
  handler[3] = &unk_100718538;
  objc_copyWeak(&v15, &location);
  v11 = objc_retain(v4);
  v14 = v11;
  dispatch_source_set_event_handler((dispatch_source_t)v10, handler);
  objc_release(v10);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceReadyTimer](self, "interfaceReadyTimer"));
  dispatch_resume((dispatch_object_t)v12);
  objc_release(v12);
  objc_release(v14);
  objc_destroyWeak(&v15);
  objc_destroyWeak(&location);
  objc_release(v11);
}