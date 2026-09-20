// -[DLWRuleResult isUdpRejectWithQUIC:] @ 0x1001b5b9c
bool __cdecl -[DLWRuleResult isUdpRejectWithQUIC:](DLWRuleResult *self, SEL a2, bool a3)
{
  DLWRuleManager *v4; // x19
  unsigned int v5; // w0
  unsigned int v6; // w21
  unsigned __int8 v7; // w20

  if ( !a3 )
    return -[DLWRuleResult isReject](self, "isReject");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult ruleManager](self, "ruleManager"));
  v5 = -[DLWRuleManager quicBlockingPolicy](v4, "quicBlockingPolicy");
  if ( v5 == 2 )
  {
    v7 = 1;
  }
  else
  {
    v6 = v5;
    if ( v5 == 3 || -[DLWRuleResult isDirect](self, "isDirect") )
    {
      v7 = 0;
    }
    else if ( -[DLWRuleResult isVpn](self, "isVpn") )
    {
      v7 = v6 == 1;
    }
    else
    {
      v7 = -[DLWRuleResult isReject](self, "isReject");
    }
  }
  objc_release(v4);
  return v7;
}
