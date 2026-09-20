// -[DLWDNSRulePolicy isVpn] @ 0x100076318
bool __cdecl -[DLWDNSRulePolicy isVpn](DLWDNSRulePolicy *self, SEL a2)
{
  bool v3; // w19
  DLWServer *v4; // x0

  if ( -[DLWDNSRulePolicy needsReloadWhenUse](self, "needsReloadWhenUse") )
    -[DLWDNSRulePolicy lookup](self, "lookup");
  if ( -[DLWDNSRulePolicy tailscale](self, "tailscale") )
    return 1;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy server](self, "server"));
  v3 = v4 != 0;
  objc_release(v4);
  return v3;
}
