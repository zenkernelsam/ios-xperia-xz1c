// -[DLWRuleManager routingRuleOfHost:] @ 0x1000906d8
id __cdecl -[DLWRuleManager routingRuleOfHost:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x20

  v4 = objc_retain(a3);
  if ( (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1
    || (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2 )
  {
    v5 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfHost:resolved:](self, "ruleOfHost:resolved:", v4, 0));
  }
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
