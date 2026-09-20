// -[DLWRuleManager routingRuleOfUserAgent:host:] @ 0x10008fb34
id __cdecl -[DLWRuleManager routingRuleOfUserAgent:host:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  id v8; // x0
  void *v9; // x21

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1
    || (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2 )
  {
    v8 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUserAgent:host:](self, "ruleOfUserAgent:host:", v6, v7));
  }
  v9 = v8;
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v9);
}
