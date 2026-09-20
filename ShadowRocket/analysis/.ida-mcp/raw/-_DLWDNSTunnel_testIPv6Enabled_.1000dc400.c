// -[DLWDNSTunnel testIPv6Enabled] @ 0x1000dc400 size=0x144
void __cdecl -[DLWDNSTunnel testIPv6Enabled](DLWDNSTunnel *self, SEL a2)
{
  DLWSentinel *v3; // x19
  unsigned int v4; // w21
  DLWDNSIPv6Probe *v5; // x19
  NSMutableSet *v6; // x20
  void *v7; // x22
  NSMutableDictionary *v8; // x23
  void *v9; // x24
  _QWORD v10[4]; // [xsp+8h] [xbp-78h] BYREF
  id v11; // [xsp+28h] [xbp-58h] BYREF
  unsigned int v12; // [xsp+30h] [xbp-50h]
  id location; // [xsp+38h] [xbp-48h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel sentinel](self, "sentinel"));
  v4 = -[DLWSentinel value](v3, "value");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel ipv6Probe](self, "ipv6Probe"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
  v7 = -[NSMutableSet copy](v6, "copy");
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
  v9 = -[NSMutableDictionary copy](v8, "copy");
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_1000DC568;
  v10[3] = &unk_10071B438;
  objc_copyWeak(&v11, &location);
  v12 = v4;
  -[DLWDNSIPv6Probe probeWithSystemServers:dnsSockets:completion:](
    v5,
    "probeWithSystemServers:dnsSockets:completion:",
    v7,
    v9,
    v10);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  objc_destroyWeak(&v11);
  objc_destroyWeak(&location);
}