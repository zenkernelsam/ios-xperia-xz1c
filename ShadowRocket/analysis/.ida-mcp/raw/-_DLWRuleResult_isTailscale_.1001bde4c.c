// -[DLWRuleResult isTailscale] @ 0x1001bde4c
bool __cdecl -[DLWRuleResult isTailscale](DLWRuleResult *self, SEL a2)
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
    v5 = -[DLWRuleResult isTailscale](v4, "isTailscale");
    objc_release(v4);
    LOBYTE(v6) = v5;
  }
  else if ( -[NSString isEqualToString:](self->_name, "isEqualToString:", CFSTR("TAILSCALE"))
         || (-[DLWRuleResult flags](self, "flags") & 0x200) != 0 )
  {
    LOBYTE(v6) = 1;
  }
  else
  {
    return ((unsigned __int64)-[DLWRuleResult value](self, "value") >> 34) & 1;
  }
  return v6;
}
