// -[DLWDNSRulePolicy initWithPolicy:] @ 0x100076088
DLWDNSRulePolicy *__cdecl -[DLWDNSRulePolicy initWithPolicy:](DLWDNSRulePolicy *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSRulePolicy *v5; // x20
  void *v6; // x21
  objc_super v8; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWDNSRulePolicy;
  v5 = -[DLWDNSRulePolicy init](&v8, "init");
  if ( v5 )
  {
    if ( v4 && objc_msgSend(v4, "length") )
    {
      -[DLWDNSRulePolicy setName:](v5, "setName:", v4);
      v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uppercaseString"));
      -[DLWDNSRulePolicy setTailscale:](v5, "setTailscale:", objc_msgSend(v6, "isEqualToString:", CFSTR("TAILSCALE")));
      objc_release(v6);
      -[DLWDNSRulePolicy setNeedsReloadWhenUse:](v5, "setNeedsReloadWhenUse:", 1);
    }
    else
    {
      -[DLWDNSRulePolicy setName:](v5, "setName:", CFSTR("DIRECT"));
    }
  }
  objc_release(v4);
  return v5;
}
