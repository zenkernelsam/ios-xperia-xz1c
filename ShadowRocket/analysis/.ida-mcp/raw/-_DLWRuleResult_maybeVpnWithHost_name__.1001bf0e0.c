// -[DLWRuleResult maybeVpnWithHost:name:] @ 0x1001bf0e0
void __cdecl -[DLWRuleResult maybeVpnWithHost:name:](DLWRuleResult *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWRuleResult *v8; // x22
  DLWRuleResult *v9; // x22
  DLWRuleManager *v10; // x23
  DLWRuleManager *v11; // x22
  DLWRuleResult *v12; // x23
  DLWRuleResult *v13; // x21
  DLWRuleResult *v14; // x0
  NSString *name; // x0
  DLWServer *server; // x0
  id group; // x0
  id v18; // x25
  DLWRuleManager *v19; // x0
  DLWRuleManager *v20; // x22
  NSString *v21; // x24
  id v22; // x26
  NSString *v23; // x0
  id v24; // x0
  void *v25; // x26
  const __CFString *v26; // x2
  DLWServer *v27; // x27
  id v28; // x28
  DLWRuleResult *v29; // x24
  DLWServer *v30; // x0
  __int64 v31; // x0
  NSString *v32; // x0
  NSString *v33; // x8
  __int64 v34; // x2
  unsigned int v35; // w23
  unsigned int v36; // w0
  id v37; // [xsp+0h] [xbp-60h] BYREF
  id v38; // [xsp+8h] [xbp-58h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
  objc_release(v8);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult sourceManager](v9, "sourceManager"));
    objc_release(v10);
    objc_release(v9);
    if ( !v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult sourceManager](self, "sourceManager"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
      -[DLWRuleResult setSourceManager:](v12, "setSourceManager:", v11);
      objc_release(v12);
      objc_release(v11);
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
    -[DLWRuleResult maybeVpnWithHost:name:](v13, "maybeVpnWithHost:name:", v6, v7);
    v14 = v13;
LABEL_5:
    objc_release(v14);
    goto LABEL_11;
  }
  if ( (-[DLWRuleResult flags](self, "flags") & 0x80) == 0 && -[DLWRuleResult isVpn](self, "isVpn") )
  {
    -[DLWRuleResult setFlags:](self, "setFlags:", -[DLWRuleResult flags](self, "flags") | 0x80);
    if ( -[DLWRuleResult isTailscale](self, "isTailscale")
      || (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("TAILSCALE")) )
    {
      name = self->_name;
      self->_name = (NSString *)CFSTR("TAILSCALE");
      objc_release(name);
      server = self->_server;
      self->_server = 0;
      objc_release(server);
      group = self->_group;
      self->_group = 0;
      objc_release(group);
      -[DLWRuleResult setFlags:](self, "setFlags:", -[DLWRuleResult flags](self, "flags") | 0x240);
      goto LABEL_11;
    }
    v18 = objc_retain(self->_group);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult ruleManager](self, "ruleManager"));
    v20 = v19;
    if ( v7 )
    {
      objc_storeStrong((id *)&self->_name, a4);
    }
    else
    {
      v38 = v18;
      v21 = (NSString *)objc_retainAutoreleasedReturnValue(
                          -[DLWRuleManager proxyNameWithResult:host:group:](
                            v19,
                            "proxyNameWithResult:host:group:",
                            self,
                            v6,
                            &v38));
      v22 = objc_retain(v38);
      objc_release(v18);
      v23 = self->_name;
      self->_name = v21;
      objc_release(v23);
      v18 = v22;
    }
    v24 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
    v25 = v24;
    if ( self->_name )
      v26 = (const __CFString *)self->_name;
    else
      v26 = CFSTR("PROXY");
    v37 = v18;
    v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v24, "serverWithName:group:", v26, &v37));
    v28 = v37;
    v29 = (DLWRuleResult *)objc_retain(v37);
    objc_release(v18);
    v30 = self->_server;
    self->_server = v27;
    objc_release(v30);
    objc_release(v25);
    objc_storeStrong(&self->_group, v28);
    if ( self->_server )
    {
      if ( v29 )
      {
        v31 = objc_opt_class(&OBJC_CLASS___DLWGroup);
        if ( (objc_opt_isKindOfClass(v29, v31) & 1) != 0 )
        {
          v32 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](self->_server, "localizedDescription"));
          v33 = self->_name;
          self->_name = v32;
          objc_release(v33);
        }
      }
      v34 = -[DLWRuleResult flags](self, "flags") | 0x40;
    }
    else
    {
      v35 = -[NSString hasPrefix:](self->_name, "hasPrefix:", CFSTR("REJECT"));
      v36 = -[DLWRuleResult flags](self, "flags");
      if ( v35 )
        v34 = v36 | 0x20;
      else
        v34 = v36 | 0x10;
    }
    -[DLWRuleResult setFlags:](self, "setFlags:", v34);
    objc_release(v20);
    v14 = v29;
    goto LABEL_5;
  }
LABEL_11:
  objc_release(v7);
  objc_release(v6);
}
