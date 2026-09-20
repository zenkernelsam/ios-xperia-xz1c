// -[DLWRuleResult isVpn] @ 0x1001bdf64
bool __cdecl -[DLWRuleResult isVpn](DLWRuleResult *self, SEL a2)
{
  DLWRuleResult *v3; // x20
  DLWRuleResult *v4; // x19
  unsigned __int8 v5; // w20
  _BOOL8 v6; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
    v5 = -[DLWRuleResult isVpn](v4, "isVpn");
    objc_release(v4);
    LOBYTE(v6) = v5;
  }
  else if ( (-[DLWRuleResult flags](self, "flags") & 0x80) != 0 )
  {
    LODWORD(v6) = (-[DLWRuleResult flags](self, "flags") >> 6) & 1;
  }
  else
  {
    return ((unsigned __int64)-[DLWRuleResult value](self, "value") >> 4) & 1;
  }
  return v6;
}
