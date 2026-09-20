// -[DLWRuleResult isReject] @ 0x1001be01c
bool __cdecl -[DLWRuleResult isReject](DLWRuleResult *self, SEL a2)
{
  DLWRuleResult *v3; // x20
  DLWRuleResult *v4; // x19
  unsigned __int8 v5; // w20
  _BOOL8 v6; // x0
  DLWHTTPRewriteRule *v7; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
    v5 = -[DLWRuleResult isReject](v4, "isReject");
    objc_release(v4);
    LOBYTE(v6) = v5;
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult rule](self, "rule"));
    objc_release(v7);
    if ( v7 )
    {
      LOBYTE(v6) = 1;
    }
    else if ( (-[DLWRuleResult flags](self, "flags") & 0x80) != 0 )
    {
      LODWORD(v6) = (-[DLWRuleResult flags](self, "flags") >> 5) & 1;
    }
    else
    {
      return ((unsigned __int64)-[DLWRuleResult value](self, "value") >> 5) & 1;
    }
  }
  return v6;
}
