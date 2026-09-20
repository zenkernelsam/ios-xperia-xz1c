// -[DLWPacketTunnelProvider reloadNetworkSettings] @ 0x100187fec size=0x10c
void __cdecl -[DLWPacketTunnelProvider reloadNetworkSettings](DLWPacketTunnelProvider *self, SEL a2)
{
  DLWLogger *v3; // x19
  _QWORD *v4; // x19
  __int64 v5; // x1
  NSObject *v6; // x20
  _QWORD v7[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( -[DLWPacketTunnelProvider isProviderInitialized](self, "isProviderInitialized")
    && !-[DLWPacketTunnelProvider isStopping](self, "isStopping") )
  {
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_1001880F8;
    v7[3] = &unk_100718448;
    v7[4] = self;
    v4 = objc_retainBlock(v7);
    if ( dispatch_get_specific(&off_10071D280) )
    {
      ((void (__fastcall *)(_QWORD *))v4[2])(v4);
    }
    else
    {
      v6 = (NSObject *)objc_retainAutoreleasedReturnValue((id)sub_100185E1C(0, v5));
      dispatch_async(v6, v4);
      objc_release(v6);
    }
    objc_release(v4);
  }
  else if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v3,
      "log:format:",
      1,
      CFSTR("tunnel provider skip network settings reload before initialization or after stop"));
    objc_release(v3);
  }
}