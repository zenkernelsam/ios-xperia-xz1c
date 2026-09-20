// -[DLWRuleManager routingRuleOfIp:resolved:port:] @ 0x10009106c
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWRuleManager routingRuleOfIp:resolved:port:](
        DLWRuleManager *self,
        SEL a2,
        id a3,
        bool a4,
        unsigned __int16 a5)
{
  __int64 v5; // x20
  _BOOL8 v6; // x22
  id v8; // x19
  id v9; // x20
  id v10; // x22
  DLWIntervalMap *v11; // x23
  id v12; // x0

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  if ( (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1
    || (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2 )
  {
    v9 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfIp:resolved:](self, "ruleOfIp:resolved:", v8, v6));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap"));
    objc_release(v11);
    if ( v11 )
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfDstPort:last:](self, "ruleOfDstPort:last:", v5, v10));
    else
      v12 = objc_retain(v10);
    v9 = v12;
    objc_release(v10);
  }
  objc_release(v8);
  return objc_autoreleaseReturnValue(v9);
}
