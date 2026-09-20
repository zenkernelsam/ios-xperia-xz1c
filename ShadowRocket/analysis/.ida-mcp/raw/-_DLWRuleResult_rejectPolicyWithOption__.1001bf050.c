// -[DLWRuleResult rejectPolicyWithOption:] @ 0x1001bf050
id __cdecl -[DLWRuleResult rejectPolicyWithOption:](DLWRuleResult *self, SEL a2, unsigned __int8 a3)
{
  if ( (unsigned __int8)(a3 - 1) > 7u )
    return CFSTR("REJECT");
  else
    return off_10071DAE0[(unsigned __int8)(a3 - 1)];
}
