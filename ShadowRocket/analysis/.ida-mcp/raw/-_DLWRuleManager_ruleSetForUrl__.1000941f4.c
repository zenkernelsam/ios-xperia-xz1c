// -[DLWRuleManager ruleSetForUrl:] @ 0x1000941f4
id __cdecl -[DLWRuleManager ruleSetForUrl:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  __CFString *v5; // x0
  __CFString *v6; // x21
  __CFString *v7; // x20

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("SYSTEM")) )
  {
    if ( objc_msgSend(v4, "caseInsensitiveCompare:", CFSTR("LAN")) )
    {
      v5 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", v4));
      v6 = v5;
      if ( !v5 )
        v5 = &stru_100735290;
      v7 = objc_retain(v5);
      objc_release(v6);
    }
    else
    {
      v7 = CFSTR("DOMAIN-SUFFIX,local\nIP-CIDR,192.168.0.0/16\nIP-CIDR,10.0.0.0/8\nIP-CIDR,172.16.0.0/12\nIP-CIDR,127.0.0.0/8\nIP-CIDR,100.64.0.0/10\n");
    }
  }
  else
  {
    v7 = CFSTR("USER-AGENT,*com.apple.mobileme.fmip1\nUSER-AGENT,*WeatherFoundation*\nUSER-AGENT,%E5%9C%B0%E5%9B%BE*\nUSER-AGENT,%E8%AE%BE%E7%BD%AE*\nUSER-AGENT,com.apple.geod*\nUSER-AGENT,com.apple.Maps\nUSER-AGENT,FindMyFriends*\nUSER-AGENT,FindMyiPhone*\nUSER-AGENT,FMDClient*\nUSER-AGENT,FMFD*\nUSER-AGENT,fmflocatord*\nUSER-AGENT,geod*\nUSER-AGENT,locationd*\nUSER-AGENT,Maps*\nDOMAIN,api.smoot.apple.com\nDOMAIN,captive.apple.com\nDOMAIN,configuration.apple.com\nDOMAIN,guzzoni.apple.com\nDOMAIN,smp-device-content.apple.com\nDOMAIN,xp.apple.com\nDOMAIN-SUFFIX,ess.apple.com\nDOMAIN-SUFFIX,push-apple.com.akadns.net\nDOMAIN-SUFFIX,push.apple.com\nDOMAIN,aod.itunes.apple.com\nDOMAIN,mesu.apple.com\nDOMAIN,api.smoot.apple.cn\nDOMAIN,gs-loc.apple.com\nDOMAIN,mvod.itunes.apple.com\nDOMAIN,streamingaudio.itunes.apple.com\nDOMAIN-SUFFIX,lcdn-locator.apple.com\nDOMAIN-SUFFIX,lcdn-registration.apple.com\nDOMAIN-SUFFIX,ls.apple.com\n");
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
