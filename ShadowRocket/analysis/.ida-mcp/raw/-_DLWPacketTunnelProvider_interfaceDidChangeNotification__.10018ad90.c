// -[DLWPacketTunnelProvider interfaceDidChangeNotification:] @ 0x10018ad90 size=0x1fc
void __cdecl -[DLWPacketTunnelProvider interfaceDidChangeNotification:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  DLWLogger *v6; // x0
  DLWLogger *v7; // x20
  const __CFString *v8; // x3
  __int64 v9; // x2
  DLWNetworkUsage *v10; // x21
  DLWInterfaceManager *v11; // x21
  unsigned __int8 v12; // w22
  id v13; // x21
  DLWLogger *v14; // x21

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 2, CFSTR("tunnel provider network interface did change"));
    objc_release(v5);
  }
  if ( -[DLWPacketTunnelProvider isStopping](self, "isStopping") )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = v6;
      v8 = CFSTR("tunnel provider skip network interface change after stop");
      v9 = 3;
LABEL_13:
      -[DLWLogger log:format:](v6, "log:format:", v9, v8);
      objc_release(v7);
    }
  }
  else
  {
    -[DLWPacketTunnelProvider setInterfaceChangeGeneration:](
      self,
      "setInterfaceChangeGeneration:",
      (char *)-[DLWPacketTunnelProvider interfaceChangeGeneration](self, "interfaceChangeGeneration") + 1);
    -[DLWPacketTunnelProvider cancelInterfaceChangeTimer](self, "cancelInterfaceChangeTimer");
    -[DLWPacketTunnelProvider cancelInterfaceChangeActionsTimer](self, "cancelInterfaceChangeActionsTimer");
    -[DLWPacketTunnelProvider cancelInterfaceReadyTimer](self, "cancelInterfaceReadyTimer");
    v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage suspend](v10, "suspend");
    objc_release(v10);
    v11 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
    v12 = -[DLWInterfaceManager isAvailable](v11, "isAvailable");
    objc_release(v11);
    if ( (v12 & 1) != 0 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider pendingStartCompletion](self, "pendingStartCompletion"));
      objc_release(v13);
      if ( v13 )
      {
        if ( byte_100804E10 == 1 )
        {
          v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("tunnel provider set tunnel network settings step0"));
          objc_release(v14);
        }
        -[DLWPacketTunnelProvider cancelInterfaceChangeActionsTimer](self, "cancelInterfaceChangeActionsTimer");
        -[DLWPacketTunnelProvider setTunnelNetworkSettingsStep0](self, "setTunnelNetworkSettingsStep0");
      }
      else
      {
        -[DLWPacketTunnelProvider scheduleInterfaceChange:](
          self,
          "scheduleInterfaceChange:",
          -[DLWPacketTunnelProvider interfaceChangeGeneration](self, "interfaceChangeGeneration"));
      }
    }
    else if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = v6;
      v8 = CFSTR("tunnel provider network interface is not available");
      v9 = 2;
      goto LABEL_13;
    }
  }
  objc_release(v4);
}