// -[DLWPacketTunnelProvider resetNetworkSettings] @ 0x1001883bc size=0x9c
void __cdecl -[DLWPacketTunnelProvider resetNetworkSettings](DLWPacketTunnelProvider *self, SEL a2)
{
  id inited; // x0
  __int64 v3; // x1
  NSObject *v4; // x19
  _QWORD v5[4]; // [xsp+0h] [xbp-40h] BYREF
  id v6; // [xsp+20h] [xbp-20h] BYREF
  id location; // [xsp+28h] [xbp-18h] BYREF

  inited = objc_initWeak(&location, self);
  v4 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_100185E1C(inited, v3));
  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_100188458;
  v5[3] = &unk_100718478;
  objc_copyWeak(&v6, &location);
  dispatch_async(v4, v5);
  objc_release(v4);
  objc_destroyWeak(&v6);
  objc_destroyWeak(&location);
}