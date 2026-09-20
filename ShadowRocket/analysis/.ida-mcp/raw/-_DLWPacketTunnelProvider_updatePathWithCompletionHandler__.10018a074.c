// -[DLWPacketTunnelProvider updatePathWithCompletionHandler:] @ 0x10018a074 size=0x13c
void __cdecl -[DLWPacketTunnelProvider updatePathWithCompletionHandler:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  void (__fastcall **v4)(_QWORD); // x19
  DLWInterfaceManager *v5; // x21
  void *v6; // x22
  unsigned int v7; // w23
  DLWLogger *v8; // x20
  _QWORD v9[4]; // [xsp+8h] [xbp-58h] BYREF
  id v10; // [xsp+28h] [xbp-38h]

  v4 = (void (__fastcall **)(_QWORD))objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider defaultPath](self, "defaultPath"));
  v7 = -[DLWInterfaceManager updateDNSServersWithPath:](v5, "updateDNSServersWithPath:", v6);
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("tunnel provider vpn network path has dns"));
      objc_release(v8);
    }
    v4[2](v4);
  }
  else
  {
    v9[0] = _NSConcreteStackBlock;
    v9[1] = 3254779904LL;
    v9[2] = sub_10018A1B0;
    v9[3] = &unk_10071D308;
    v10 = objc_retain(v4);
    -[DLWPacketTunnelProvider setTunnelNetworkSettings:completionHandler:](
      self,
      "setTunnelNetworkSettings:completionHandler:",
      0,
      v9);
    objc_release(v10);
  }
  objc_release(v4);
}