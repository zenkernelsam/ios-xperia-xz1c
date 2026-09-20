// -[DLWPacketTunnelProvider setTunnelNetworkSettingsStep0] @ 0x10018aab0 size=0x108
void __cdecl -[DLWPacketTunnelProvider setTunnelNetworkSettingsStep0](DLWPacketTunnelProvider *self, SEL a2)
{
  DLWLogger *v3; // x20
  _QWORD v4[4]; // [xsp+0h] [xbp-40h] BYREF
  id v5; // [xsp+20h] [xbp-20h] BYREF
  id location; // [xsp+28h] [xbp-18h] BYREF

  if ( (-[DLWPacketTunnelProvider flags](self, "flags") & 0x10) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v3,
        "log:format:",
        3,
        CFSTR("tunnel provider coalesce network interface change while starting"));
      objc_release(v3);
    }
    -[DLWPacketTunnelProvider setFlags:](self, "setFlags:", -[DLWPacketTunnelProvider flags](self, "flags") | 0x20);
  }
  else
  {
    -[DLWPacketTunnelProvider setFlags:](self, "setFlags:", -[DLWPacketTunnelProvider flags](self, "flags") | 0x10);
    objc_initWeak(&location, self);
    v4[0] = _NSConcreteStackBlock;
    v4[1] = 3254779904LL;
    v4[2] = sub_10018ABD4;
    v4[3] = &unk_100718478;
    objc_copyWeak(&v5, &location);
    -[DLWPacketTunnelProvider updatePathWithCompletionHandler:](self, "updatePathWithCompletionHandler:", v4);
    objc_destroyWeak(&v5);
    objc_destroyWeak(&location);
  }
}