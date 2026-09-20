// -[DLWRuleManager routingRuleOfIp:resolved:] @ 0x100090fe4
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWRuleManager routingRuleOfIp:resolved:](DLWRuleManager *self, SEL a2, id a3, bool a4)
{
  _BOOL8 v4; // x20
  id v6; // x19
  id v7; // x0
  void *v8; // x20

  v4 = a4;
  v6 = objc_retain(a3);
  if ( (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1
    || (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2 )
  {
    v7 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfIp:resolved:](self, "ruleOfIp:resolved:", v6, v4));
  }
  v8 = v7;
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}
