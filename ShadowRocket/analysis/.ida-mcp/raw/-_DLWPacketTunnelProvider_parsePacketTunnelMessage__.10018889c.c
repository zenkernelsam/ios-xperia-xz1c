// -[DLWPacketTunnelProvider parsePacketTunnelMessage:] @ 0x10018889c size=0x858
void __cdecl -[DLWPacketTunnelProvider parsePacketTunnelMessage:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x20
  void *v6; // x22
  void *v7; // x20
  DLWLogger *v8; // x0
  DLWDNSTunnel *v9; // x21
  void *v10; // x22
  DLWDNSTunnel *v11; // x0
  void *v12; // x21
  void *v13; // x22
  DLWTcpTunnel *v14; // x21
  __objc2_class *v15; // x0
  DLWRoutingManager *v16; // x22
  void *v17; // x23
  DLWRuleManager *v18; // x22
  DLWDNSTunnel *v19; // x22
  void *v20; // x23
  __int64 v21; // x0
  DLWTailscaleTunnel *v22; // x21
  DLWGroupManager *v23; // x22
  id v24; // x22
  DLWRoutingManager *v25; // x22
  DLWMuxManager *v26; // x22

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("action")));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("tunnel provider parse packet tunnel message => %@"), v6);
    objc_release(v6);
    objc_release(v5);
  }
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("action")));
  if ( !(unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWTruncateDNSLoggingAction")) )
  {
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWToggleDNSLoggingAction")) )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("enable")));
      -[DLWDNSTunnel loggingEnabled:](v9, "loggingEnabled:", objc_msgSend(v10, "boolValue"));
LABEL_8:
      objc_release(v10);
      goto LABEL_9;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWTruncateProxyLoggingAction")) )
    {
      v8 = (DLWLogger *)objc_retainAutoreleasedReturnValue(+[DLWLoggingManager requestManager](&OBJC_CLASS___DLWLoggingManager, "requestManager"));
      goto LABEL_5;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWToggleProxyLoggingAction")) )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("enable")));
      v13 = objc_msgSend(v12, "boolValue");
      objc_release(v12);
      v14 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
      -[DLWTcpTunnel loggingEnabled:](v14, "loggingEnabled:", v13);
      objc_release(v14);
      v9 = objc_retainAutoreleasedReturnValue(+[DLWUdpTunnel sharedInstance](&OBJC_CLASS___DLWUdpTunnel, "sharedInstance"));
      -[DLWDNSTunnel loggingEnabled:](v9, "loggingEnabled:", v13);
      goto LABEL_9;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWToggleProxyShareAction")) )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWProxyTunnel sharedInstance](&OBJC_CLASS___DLWProxyTunnel, "sharedInstance"));
      -[DLWDNSTunnel update](v9, "update");
      goto LABEL_9;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWToggleDebugLoggingAction")) )
    {
      -[DLWPacketTunnelProvider debugMaybeEnable](self, "debugMaybeEnable");
      v15 = &OBJC_CLASS___DLWProxyTunnel;
LABEL_20:
      v9 = objc_retainAutoreleasedReturnValue(-[__objc2_class sharedInstance](v15, "sharedInstance"));
      -[DLWDNSTunnel reload](v9, "reload");
      goto LABEL_9;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWCleanDebugLoggingAction")) )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      goto LABEL_5;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWReloadProxyBackendAction")) )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWRoutingManager sharedInstance](&OBJC_CLASS___DLWRoutingManager, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("server")));
      -[DLWRoutingManager useServer:](v16, "useServer:", v17);
      objc_release(v17);
      objc_release(v16);
      v18 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      -[DLWRuleManager reloadRouting](v18, "reloadRouting");
LABEL_25:
      objc_release(v18);
      -[DLWPacketTunnelProvider handleModeratedPolicy](self, "handleModeratedPolicy");
      goto LABEL_11;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWResetFallbackAction")) )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWRoutingManager sharedInstance](&OBJC_CLASS___DLWRoutingManager, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("value")));
      -[DLWDNSTunnel resetFallback:](v9, "resetFallback:", objc_msgSend(v10, "boolValue"));
      goto LABEL_8;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWHideVPNIconAction"))
      || (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWResetNetworkSettingsAction")) )
    {
      -[DLWPacketTunnelProvider resetNetworkSettings](self, "resetNetworkSettings");
      goto LABEL_11;
    }
    if ( ((unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWReassertTunnelProviderAction")) & 1) != 0
      || (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWReloadRuleFileAction")) )
    {
LABEL_33:
      -[DLWPacketTunnelProvider reloadNetworkSettings](self, "reloadNetworkSettings");
      goto LABEL_11;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWStopTunnelProviderAction")) )
    {
      -[DLWPacketTunnelProvider stopTunnelWithReason:completionHandler:](
        self,
        "stopTunnelWithReason:completionHandler:",
        1,
        &stru_10071D3A8);
      goto LABEL_11;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWPingAtTunnelAction")) )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWTestTunnel sharedInstance](&OBJC_CLASS___DLWTestTunnel, "sharedInstance"));
      -[DLWDNSTunnel testWithOptions:](v9, "testWithOptions:", v4);
      goto LABEL_9;
    }
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWTailscaleSettingsReloadAction")) )
    {
      v19 = (DLWDNSTunnel *)objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("DLWTailscaleEnable")));
      v21 = objc_opt_class(&OBJC_CLASS___NSNumber);
      if ( (objc_opt_isKindOfClass(v20, v21) & 1) != 0 )
      {
        -[DLWDNSTunnel setBool:forKey:](
          v19,
          "setBool:forKey:",
          objc_msgSend(v20, "boolValue"),
          CFSTR("DLWTailscaleEnable"));
        -[DLWDNSTunnel synchronize](v19, "synchronize");
      }
      -[DLWPacketTunnelProvider setTailscaleEnabled:](
        self,
        "setTailscaleEnabled:",
        -[DLWDNSTunnel boolForKey:](v19, "boolForKey:", CFSTR("DLWTailscaleEnable")));
      v22 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
      -[DLWTailscaleTunnel reload](v22, "reload");
      objc_release(v22);
      objc_release(v20);
    }
    else
    {
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWGroupSettingsReloadAction")) )
      {
        v23 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
        -[DLWGroupManager reload](v23, "reload");
        objc_release(v23);
        v24 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
        objc_msgSend(v24, "reload");
        objc_release(v24);
        v25 = objc_retainAutoreleasedReturnValue(+[DLWRoutingManager sharedInstance](&OBJC_CLASS___DLWRoutingManager, "sharedInstance"));
        -[DLWRoutingManager restart](v25, "restart");
        objc_release(v25);
        v26 = objc_retainAutoreleasedReturnValue(+[DLWMuxManager sharedInstance](&OBJC_CLASS___DLWMuxManager, "sharedInstance"));
        -[DLWMuxManager close](v26, "close");
        objc_release(v26);
        -[DLWPacketTunnelProvider reloadAllTimelines](self, "reloadAllTimelines");
        goto LABEL_11;
      }
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWReloadUdpTunnelAction")) )
      {
        v15 = &OBJC_CLASS___DLWUdpTunnel;
        goto LABEL_20;
      }
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWReloadProxyChainAction")) )
        goto LABEL_33;
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWResetStatisticsAction")) )
      {
        v9 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWDNSTunnel reset](v9, "reset");
        goto LABEL_9;
      }
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWTcpMaxReadLengthAction")) )
      {
        v9 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("value")));
        -[DLWDNSTunnel setMaxReadLength:](v9, "setMaxReadLength:", (int)objc_msgSend(v10, "intValue"));
        goto LABEL_8;
      }
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWTcpTLSLibraryAction")) )
      {
        v9 = (DLWDNSTunnel *)objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("value")));
        -[DLWDNSTunnel setTlsLibrary:](v9, "setTlsLibrary:", v10);
        goto LABEL_8;
      }
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWPolicyGroupUpdateAction")) )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        -[DLWRuleManager updateProxyGroup:](v18, "updateProxyGroup:", v4);
        goto LABEL_25;
      }
      if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWGeolite2DatabaseUpdateAction")) )
      {
        v9 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("file")));
        -[DLWDNSTunnel updateMmdb:](v9, "updateMmdb:", v10);
        goto LABEL_8;
      }
      if ( !(unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("DLWTcpTLSFingerprintAction")) )
        goto LABEL_11;
      v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("value")));
      -[DLWPacketTunnelProvider updateTLSFingerprint:](self, "updateTLSFingerprint:", v19);
    }
    v11 = v19;
    goto LABEL_10;
  }
  v8 = (DLWLogger *)objc_retainAutoreleasedReturnValue(+[DLWLoggingManager dnsManager](&OBJC_CLASS___DLWLoggingManager, "dnsManager"));
LABEL_5:
  v9 = (DLWDNSTunnel *)v8;
  -[DLWLogger truncate](v8, "truncate");
LABEL_9:
  v11 = v9;
LABEL_10:
  objc_release(v11);
LABEL_11:
  objc_release(v7);
  objc_release(v4);
}