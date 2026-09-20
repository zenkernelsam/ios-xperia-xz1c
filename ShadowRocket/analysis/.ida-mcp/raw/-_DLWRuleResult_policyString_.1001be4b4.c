// -[DLWRuleResult policyString] @ 0x1001be4b4
id __cdecl -[DLWRuleResult policyString](DLWRuleResult *self, SEL a2)
{
  __CFString *v3; // x19
  DLWRegexRule *v4; // x20
  DLWRegexRule *v5; // x20
  __CFString *v6; // x0
  unsigned __int64 v7; // x0
  int v8; // w9
  __CFString *v9; // x0
  id group; // x0
  __CFString *name; // x0

  if ( !-[DLWRuleResult isTailscale](self, "isTailscale") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult regex](self, "regex"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult regex](self, "regex"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule policy](v5, "policy"));
LABEL_5:
      v3 = v6;
      objc_release(v5);
      return objc_autoreleaseReturnValue(v3);
    }
    v7 = -[DLWRuleResult value](self, "value");
    if ( v7 )
    {
      if ( (v7 & 0x20) != 0 )
      {
        if ( (v7 & 0x10) != 0 )
          v8 = 63;
        else
          v8 = 15;
        v9 = (__CFString *)objc_retainAutoreleasedReturnValue(
                             -[DLWRuleResult rejectPolicyWithOption:](
                               self,
                               "rejectPolicyWithOption:",
                               v8 & (unsigned int)(v7 >> 8)));
      }
      else
      {
        if ( (v7 & 0x10) == 0 )
          goto LABEL_9;
        group = self->_group;
        if ( group )
        {
          v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(group, "name"));
          v6 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule uppercaseString](v5, "uppercaseString"));
          goto LABEL_5;
        }
        if ( self->_name )
          name = (__CFString *)self->_name;
        else
          name = CFSTR("PROXY");
        v9 = objc_retain(name);
      }
      v3 = v9;
      return objc_autoreleaseReturnValue(v3);
    }
LABEL_9:
    v3 = CFSTR("DIRECT");
    return objc_autoreleaseReturnValue(v3);
  }
  v3 = CFSTR("TAILSCALE");
  return objc_autoreleaseReturnValue(v3);
}
