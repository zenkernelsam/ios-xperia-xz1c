// -[DLWPacketTunnelProvider scheduleInterfaceChangeActionsWithGeneration:] @ 0x10018768c size=0x164
void __cdecl -[DLWPacketTunnelProvider scheduleInterfaceChangeActionsWithGeneration:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        unsigned __int64 a3)
{
  id inited; // x0
  __int64 v6; // x1
  NSObject *v7; // x21
  dispatch_source_t v8; // x22
  OS_dispatch_source *v9; // x21
  dispatch_time_t v10; // x0
  OS_dispatch_source *v11; // x21
  OS_dispatch_source *v12; // x19
  _QWORD handler[4]; // [xsp+8h] [xbp-58h] BYREF
  id v14[2]; // [xsp+28h] [xbp-38h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  -[DLWPacketTunnelProvider cancelInterfaceChangeActionsTimer](self, "cancelInterfaceChangeActionsTimer");
  inited = objc_initWeak(&location, self);
  v7 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_100185E1C(inited, v6));
  v8 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, v7);
  -[DLWPacketTunnelProvider setInterfaceChangeActionsTimer:](self, "setInterfaceChangeActionsTimer:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceChangeActionsTimer](self, "interfaceChangeActionsTimer"));
  v10 = dispatch_time(0, 2000000000);
  dispatch_source_set_timer((dispatch_source_t)v9, v10, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceChangeActionsTimer](self, "interfaceChangeActionsTimer"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_100187814;
  handler[3] = &unk_1007198D8;
  objc_copyWeak(v14, &location);
  v14[1] = (id)a3;
  dispatch_source_set_event_handler((dispatch_source_t)v11, handler);
  objc_release(v11);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceChangeActionsTimer](self, "interfaceChangeActionsTimer"));
  dispatch_resume((dispatch_object_t)v12);
  objc_release(v12);
  objc_destroyWeak(v14);
  objc_destroyWeak(&location);
}