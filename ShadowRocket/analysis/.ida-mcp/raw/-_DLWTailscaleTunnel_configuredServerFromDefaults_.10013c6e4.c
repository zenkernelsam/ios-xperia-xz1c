// -[DLWTailscaleTunnel configuredServerFromDefaults] @ 0x10013c6e4 size=0x1fc
id __cdecl -[DLWTailscaleTunnel configuredServerFromDefaults](DLWTailscaleTunnel *self, SEL a2)
{
  id v3; // x19
  __int64 v4; // x1
  void *v5; // x20
  void *v6; // x22
  id v7; // x21
  void *v8; // x21
  id v9; // x22
  void *v10; // x21
  id v11; // x22

  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  -[DLWTailscaleTunnel setEnabled:](self, "setEnabled:", objc_msgSend(v3, "boolForKey:", CFSTR("DLWTailscaleEnable")));
  if ( -[DLWTailscaleTunnel enabled](self, "enabled") )
  {
    atomic_store(
      (unsigned __int8)objc_msgSend(v3, "boolForKey:", CFSTR("DLWTailscaleUseSubnets")),
      (unsigned __int8 *)&self->_subnetRoutesEnabled);
    atomic_store(
      (unsigned __int8)objc_msgSend(v3, "boolForKey:", CFSTR("DLWTailscaleLowPowerMode")),
      (unsigned __int8 *)&self->_lowPowerMode);
    v5 = (void *)objc_opt_new(&OBJC_CLASS___DLWServer, v4);
    objc_msgSend(v5, "setType:", CFSTR("Tailscale"));
    objc_msgSend(v5, "setUuid:", CFSTR("tailscale-global"));
    objc_msgSend(v5, "setTitle:", CFSTR("Tailscale"));
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("DLWTailscaleControlURL")));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel normalizedControlURL:](self, "normalizedControlURL:", v6));
    objc_msgSend(v5, "setHost:", v7);
    objc_release(v7);
    objc_release(v6);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("DLWTailscaleAuthKey")));
    v9 = objc_retainAutoreleasedReturnValue((id)sub_10013C654());
    objc_msgSend(v5, "setPassword:", v9);
    objc_release(v9);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringForKey:", CFSTR("DLWTailscaleExitNode")));
    v11 = objc_retainAutoreleasedReturnValue((id)sub_10013C654());
    objc_msgSend(v5, "setPath:", v11);
    objc_release(v11);
    objc_release(v10);
    objc_msgSend(v5, "setOta:", objc_msgSend(v3, "boolForKey:", CFSTR("DLWTailscaleAlwaysUseDerp")));
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}