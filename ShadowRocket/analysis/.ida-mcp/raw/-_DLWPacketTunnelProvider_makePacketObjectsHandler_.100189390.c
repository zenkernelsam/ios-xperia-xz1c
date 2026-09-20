// -[DLWPacketTunnelProvider makePacketObjectsHandler] @ 0x100189390 size=0x88
id __cdecl -[DLWPacketTunnelProvider makePacketObjectsHandler](DLWPacketTunnelProvider *self, SEL a2)
{
  _QWORD *v2; // x19
  _QWORD v4[4]; // [xsp+0h] [xbp-40h] BYREF
  id v5; // [xsp+20h] [xbp-20h] BYREF
  id location; // [xsp+28h] [xbp-18h] BYREF

  objc_initWeak(&location, self);
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_100189418;
  v4[3] = &unk_10071D3C8;
  objc_copyWeak(&v5, &location);
  v2 = objc_retainBlock(v4);
  objc_destroyWeak(&v5);
  objc_destroyWeak(&location);
  return objc_autoreleaseReturnValue(v2);
}