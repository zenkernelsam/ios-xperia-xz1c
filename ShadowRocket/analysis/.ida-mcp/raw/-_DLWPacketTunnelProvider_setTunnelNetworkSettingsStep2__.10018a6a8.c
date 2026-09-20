// -[DLWPacketTunnelProvider setTunnelNetworkSettingsStep2:] @ 0x10018a6a8 size=0x104
void __cdecl -[DLWPacketTunnelProvider setTunnelNetworkSettingsStep2:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  DLWLogger *v6; // x21

  v4 = objc_retain(a3);
  if ( v4 )
  {
    -[DLWPacketTunnelProvider setProviderInitialized:](self, "setProviderInitialized:", 0);
    -[DLWPacketTunnelProvider cancelInterfaceReadyTimer](self, "cancelInterfaceReadyTimer");
    -[DLWPacketTunnelProvider cancelTunnelWithError:](self, "cancelTunnelWithError:", v4);
  }
  else
  {
    if ( (unsigned int)-[DLWPacketTunnelProvider reasserting](self, "reasserting") )
    {
      if ( byte_100804E10 == 1 )
      {
        v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v5, "log:format:", 2, CFSTR("tunnel provider stop networking reasserting"));
        objc_release(v5);
      }
      -[DLWPacketTunnelProvider setReasserting:](self, "setReasserting:", 0);
    }
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("tunnel provider start read packet from tunnel"));
      objc_release(v6);
    }
    -[DLWPacketTunnelProvider asyncReadAndProcessPackets](self, "asyncReadAndProcessPackets");
    -[DLWPacketTunnelProvider reloadAllWidgets](self, "reloadAllWidgets");
  }
  objc_release(v4);
}