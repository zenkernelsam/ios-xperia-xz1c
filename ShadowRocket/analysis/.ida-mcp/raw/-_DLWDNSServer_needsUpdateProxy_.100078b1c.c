// -[DLWDNSServer needsUpdateProxy] @ 0x100078b1c
bool __cdecl -[DLWDNSServer needsUpdateProxy](DLWDNSServer *self, SEL a2)
{
  DLWDNSRulePolicy *policy; // x0
  DLWServer *v4; // x19
  unsigned int v5; // w0
  bool v6; // zf
  unsigned int v7; // w21
  bool v8; // w20
  DLWServer *v9; // x0

  policy = self->_policy;
  if ( !policy )
    return 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy server](policy, "server"));
  v5 = -[DLWDNSRulePolicy isVpn](self->_policy, "isVpn");
  if ( v4 )
    v6 = 0;
  else
    v6 = v5 == 0;
  if ( v6 )
  {
    v8 = 0;
  }
  else
  {
    v7 = v5;
    -[DLWDNSRulePolicy lookup](self->_policy, "lookup");
    if ( v7 == -[DLWDNSRulePolicy isVpn](self->_policy, "isVpn") )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy server](self->_policy, "server"));
      v8 = v4 != v9;
      objc_release(v9);
    }
    else
    {
      v8 = 1;
    }
  }
  objc_release(v4);
  return v8;
}
