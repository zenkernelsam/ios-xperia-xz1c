// -[DLWDNSRulePolicy lookup] @ 0x100076160
void __cdecl -[DLWDNSRulePolicy lookup](DLWDNSRulePolicy *self, SEL a2)
{
  DLWRuleManager *v3; // x22
  NSString *v4; // x23
  id v5; // x20
  __CFString *v6; // x21
  DLWTailscaleTunnel *v7; // x22
  id v8; // x23
  id v9; // x22
  void *v10; // x23
  const __CFString *v11; // x24
  const __CFString *v12; // x2
  id v13; // [xsp+0h] [xbp-40h] BYREF
  id v14; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy name](self, "name"));
  v14 = 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupMatchedPolicy:group:](v3, "lookupMatchedPolicy:group:", v4, &v14));
  v6 = (__CFString *)objc_retain(v14);
  objc_release(v4);
  objc_release(v3);
  if ( -[DLWDNSRulePolicy tailscale](self, "tailscale")
    || (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("TAILSCALE")) )
  {
    -[DLWDNSRulePolicy setTailscale:](self, "setTailscale:", 1);
    v7 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel exitNodeRoutingServer](v7, "exitNodeRoutingServer"));
    -[DLWDNSRulePolicy setServer:](self, "setServer:", v8);
    objc_release(v8);
    objc_release(v7);
    -[DLWDNSRulePolicy setGroup:](self, "setGroup:", 0);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
    v13 = v6;
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "serverWithName:group:", v5, &v13));
    v11 = (const __CFString *)objc_retain(v13);
    objc_release(v6);
    -[DLWDNSRulePolicy setServer:](self, "setServer:", v10);
    objc_release(v10);
    objc_release(v9);
    if ( v11 )
      v12 = v11;
    else
      v12 = CFSTR("PROXY");
    -[DLWDNSRulePolicy setGroup:](self, "setGroup:", v12);
    v6 = (__CFString *)v11;
  }
  -[DLWDNSRulePolicy setNeedsReloadWhenUse:](self, "setNeedsReloadWhenUse:", 0);
  objc_release(v5);
  objc_release(v6);
}
