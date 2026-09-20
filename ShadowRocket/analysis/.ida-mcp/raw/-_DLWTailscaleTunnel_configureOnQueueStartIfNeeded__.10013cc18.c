// -[DLWTailscaleTunnel configureOnQueueStartIfNeeded:] @ 0x10013cc18 size=0x410
void __cdecl -[DLWTailscaleTunnel configureOnQueueStartIfNeeded:](DLWTailscaleTunnel *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w23
  id v5; // x19
  id v6; // x20
  void *v7; // x24
  DLWTailscaleRouteState *v8; // x21
  id v9; // x25
  unsigned __int8 v10; // w24
  DLWTailscaleSocket *v11; // x0
  DLWTailscaleSocket *v12; // x25
  NSString *v13; // x26
  unsigned __int8 v14; // w27
  DLWTailscaleSocket *v15; // x24
  DLWLogger *v16; // x24
  DLWTailscaleSocket *v17; // x24
  DLWTailscaleSocket *v18; // x24
  unsigned __int8 v19; // w8
  __int64 v20; // x1
  void *v21; // x25
  DLWLogger *v22; // x26
  void *v23; // x0
  void *v24; // x27
  DLWLogger *v25; // x23
  DLWTailscaleSocket *v26; // x22
  DLWTailscaleSocket *v27; // x0
  DLWTailscaleSocket *v28; // x24
  unsigned __int8 v29; // w8
  DLWTailscaleSocket *v30; // x23
  void *v31; // x0
  void *v32; // x28
  id v33; // [xsp+8h] [xbp-58h]

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel configuredServerFromDefaults](self, "configuredServerFromDefaults"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel identifierForServer:](self, "identifierForServer:", v5));
  v7 = objc_msgSend(v6, "length");
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routeState](self, "routeState"));
  if ( !v7 )
  {
    if ( byte_100804E10 == 1 )
    {
      v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v25, "log:format:", 2, CFSTR("tailscale tunnel: global module disabled, stopping"));
      objc_release(v25);
    }
    -[DLWTailscaleTunnel setRouteState:](self, "setRouteState:", 0);
    -[DLWTailscaleTunnel setServerIdentifier:](self, "setServerIdentifier:", 0);
    -[DLWTailscaleTunnel updateAvailabilityOnQueue](self, "updateAvailabilityOnQueue");
    v26 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v8, "socket"));
    -[DLWTailscaleSocket stopAndWait](v26, "stopAndWait");
    v27 = v26;
    goto LABEL_25;
  }
  v9 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v10 = (unsigned __int8)objc_msgSend(v9, "boolForKey:", CFSTR("DLWTailscaleResetIdentity"));
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v8, "socket"));
  if ( !v11
    || (v12 = v11,
        v13 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel serverIdentifier](self, "serverIdentifier")),
        v14 = -[NSString isEqualToString:](v13, "isEqualToString:", v6),
        objc_release(v13),
        objc_release(v12),
        v10 & 1 | ((v14 & 1) == 0)) )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v8, "socket"));
    objc_release(v15);
    if ( v15 )
    {
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v16, "log:format:", 2, CFSTR("tailscale tunnel: replacing global module"));
        objc_release(v16);
      }
      -[DLWTailscaleTunnel setRouteState:](self, "setRouteState:", 0);
      -[DLWTailscaleTunnel setServerIdentifier:](self, "setServerIdentifier:", 0);
      -[DLWTailscaleTunnel updateAvailabilityOnQueue](self, "updateAvailabilityOnQueue");
      v17 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v8, "socket"));
      -[DLWTailscaleSocket stopAndWait](v17, "stopAndWait");
      objc_release(v17);
    }
    v18 = -[DLWTailscaleSocket initWithServer:](objc_alloc(&OBJC_CLASS___DLWTailscaleSocket), "initWithServer:", v5);
    v19 = atomic_load((unsigned __int8 *)&self->_lowPowerMode);
    -[DLWTailscaleSocket setLowPowerMode:](v18, "setLowPowerMode:", v19 & 1);
    objc_msgSend(v5, "setLowSocket:", v18);
    v21 = (void *)objc_opt_new(&OBJC_CLASS___DLWTailscaleRouteState, v20);
    objc_msgSend(v21, "setServer:", v5);
    objc_msgSend(v21, "setSocket:", v18);
    -[DLWTailscaleTunnel setRouteState:](self, "setRouteState:", v21);
    -[DLWTailscaleTunnel setServerIdentifier:](self, "setServerIdentifier:", v6);
    if ( byte_100804E10 == 1 )
    {
      v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "title"));
      v24 = v23;
      if ( v23 )
      {
        -[DLWLogger log:format:](
          v22,
          "log:format:",
          2,
          CFSTR("tailscale tunnel: configured global module with %@"),
          v23);
      }
      else
      {
        v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "host"));
        v32 = v31;
        if ( v31 )
        {
          -[DLWLogger log:format:](
            v22,
            "log:format:",
            2,
            CFSTR("tailscale tunnel: configured global module with %@"),
            v31);
        }
        else
        {
          v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "uuid"));
          -[DLWLogger log:format:](
            v22,
            "log:format:",
            2,
            CFSTR("tailscale tunnel: configured global module with %@"),
            v33);
          objc_release(v33);
        }
        objc_release(v32);
      }
      objc_release(v24);
      objc_release(v22);
    }
    if ( v3 )
      -[DLWTailscaleSocket start](v18, "start");
    -[DLWTailscaleTunnel updateAvailabilityOnQueue](self, "updateAvailabilityOnQueue");
    objc_release(v21);
    v27 = v18;
LABEL_25:
    objc_release(v27);
    goto LABEL_26;
  }
  v28 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v8, "socket"));
  v29 = atomic_load((unsigned __int8 *)&self->_lowPowerMode);
  -[DLWTailscaleSocket setLowPowerMode:](v28, "setLowPowerMode:", v29 & 1);
  objc_release(v28);
  if ( v3 )
  {
    v30 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleRouteState socket](v8, "socket"));
    -[DLWTailscaleSocket start](v30, "start");
    objc_release(v30);
  }
  -[DLWTailscaleTunnel updateAvailabilityOnQueue](self, "updateAvailabilityOnQueue");
LABEL_26:
  objc_release(v8);
  objc_release(v6);
  objc_release(v5);
}