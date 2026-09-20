// -[DLWPacketTunnelProvider startTunnelWithOptions:completionHandler:] @ 0x1001862cc size=0x1b0
void __cdecl -[DLWPacketTunnelProvider startTunnelWithOptions:completionHandler:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x20
  id v7; // x21
  id v8; // x21
  void *v9; // x21
  DLWInterfaceManager *v10; // x20
  __int64 v11; // x1
  id v12; // x21
  NSNotificationCenter *v13; // x20

  objc_storeStrong((id *)&qword_1008017B0, self);
  v6 = objc_retain(a4);
  -[DLWPacketTunnelProvider debugSystemInformation](self, "debugSystemInformation");
  -[DLWPacketTunnelProvider debugMemoryDescription](self, "debugMemoryDescription");
  -[DLWPacketTunnelProvider iniTLSFingerprint](self, "iniTLSFingerprint");
  v7 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  -[DLWPacketTunnelProvider setTailscaleEnabled:](
    self,
    "setTailscaleEnabled:",
    objc_msgSend(v7, "boolForKey:", CFSTR("DLWTailscaleEnable")));
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  -[DLWPacketTunnelProvider setSideStoreCompatibility:](
    self,
    "setSideStoreCompatibility:",
    objc_msgSend(v8, "boolForKey:", CFSTR("group.com.liguangming.SideStoreCompatibility")));
  objc_release(v8);
  v9 = objc_msgSend(v6, "copy");
  objc_release(v6);
  -[DLWPacketTunnelProvider setPendingStartCompletion:](self, "setPendingStartCompletion:", v9);
  objc_release(v9);
  -[DLWPacketTunnelProvider setFlags:](self, "setFlags:", 0);
  -[DLWPacketTunnelProvider setStopping:](self, "setStopping:", 0);
  -[DLWPacketTunnelProvider setProviderInitialized:](self, "setProviderInitialized:", 0);
  -[DLWPacketTunnelProvider scheduleTunnelStartTimeout](self, "scheduleTunnelStartTimeout");
  v10 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v12 = objc_retainAutoreleasedReturnValue((id)sub_100185E1C(v10, v11));
  -[DLWInterfaceManager startMonitorWithQueue:](v10, "startMonitorWithQueue:", v12);
  objc_release(v12);
  objc_release(v10);
  v13 = objc_retainAutoreleasedReturnValue(+[NSNotificationCenter defaultCenter](&OBJC_CLASS___NSNotificationCenter, "defaultCenter"));
  -[NSNotificationCenter addObserver:selector:name:object:](
    v13,
    "addObserver:selector:name:object:",
    self,
    "interfaceDidChangeNotification:",
    CFSTR("DLWInterfaceDidChangeNotification"),
    0);
  objc_release(v13);
  -[DLWPacketTunnelProvider setProviderInitialized:](self, "setProviderInitialized:", 1);
}