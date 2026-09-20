// -[DLWRuleManager routingRuleOfHost:port:] @ 0x100090474
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWRuleManager routingRuleOfHost:port:](DLWRuleManager *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x20
  id v6; // x19
  id v7; // x20
  id v8; // x22
  DLWIntervalMap *v9; // x23
  id v10; // x0

  v4 = a4;
  v6 = objc_retain(a3);
  if ( (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1
    || (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2 )
  {
    v7 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfHost:resolved:](self, "ruleOfHost:resolved:", v6, 0));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap"));
    objc_release(v9);
    if ( v9 )
      v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfDstPort:last:](self, "ruleOfDstPort:last:", v4, v8));
    else
      v10 = objc_retain(v8);
    v7 = v10;
    objc_release(v8);
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v7);
}
