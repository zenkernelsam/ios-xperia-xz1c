// -[DLWRuleManager ruleOfFinal] @ 0x10008fbd0
id __cdecl -[DLWRuleManager ruleOfFinal](DLWRuleManager *self, SEL a2)
{
  unsigned __int64 v4; // x20
  id v5; // x19

  if ( (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1
    || (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2 )
  {
    return objc_autoreleaseReturnValue(-[DLWRuleManager newRoutingResult](self, "newRoutingResult"));
  }
  v4 = -[DLWRuleManager finalValue](self, "finalValue");
  v5 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
  objc_msgSend(v5, "setValue:", v4);
  return objc_autoreleaseReturnValue(v5);
}
