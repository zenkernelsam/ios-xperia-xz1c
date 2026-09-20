// -[DLWPacketTunnelProvider setTunnelNetworkSettingsStep3] @ 0x10018a4d0 size=0x88
void __cdecl -[DLWPacketTunnelProvider setTunnelNetworkSettingsStep3](DLWPacketTunnelProvider *self, SEL a2)
{
  _QWORD v3[4]; // [xsp+0h] [xbp-40h] BYREF
  id v4; // [xsp+20h] [xbp-20h] BYREF
  id location; // [xsp+28h] [xbp-18h] BYREF

  objc_initWeak(&location, self);
  v3[0] = _NSConcreteStackBlock;
  v3[1] = 3254779904LL;
  v3[2] = sub_10018A574;
  v3[3] = &unk_10071D378;
  objc_copyWeak(&v4, &location);
  -[DLWPacketTunnelProvider lookupWithCompletionHandler:](self, "lookupWithCompletionHandler:", v3);
  objc_destroyWeak(&v4);
  objc_destroyWeak(&location);
}