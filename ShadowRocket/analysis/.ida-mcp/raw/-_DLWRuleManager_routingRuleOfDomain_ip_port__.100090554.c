// -[DLWRuleManager routingRuleOfDomain:ip:port:] @ 0x100090554
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWRuleManager routingRuleOfDomain:ip:port:](
        DLWRuleManager *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x21
  id v8; // x19
  id v9; // x20
  id v10; // x21
  id v11; // x23
  id v12; // x24
  unsigned int v13; // w25
  id v14; // x25
  DLWIntervalMap *v15; // x24
  id v16; // x0

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1
    || (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2 )
  {
    v10 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
  }
  else
  {
    if ( objc_msgSend(v9, "length") )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfHost:resolved:](self, "ruleOfHost:resolved:", v9, 0));
      if ( objc_msgSend(v8, "length") )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfDomain:](self, "ruleOfDomain:", v8));
        v13 = (unsigned int)objc_msgSend(v12, "order");
        if ( v13 < (unsigned int)objc_msgSend(v11, "order") )
        {
          v14 = objc_retain(v12);
          objc_release(v11);
          v11 = v14;
        }
        objc_release(v12);
      }
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfDomain:](self, "ruleOfDomain:", v8));
    }
    v15 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager dstPortMap](self, "dstPortMap"));
    objc_release(v15);
    if ( v15 )
      v16 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfDstPort:last:](self, "ruleOfDstPort:last:", v5, v11));
    else
      v16 = objc_retain(v11);
    v10 = v16;
    objc_release(v11);
  }
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v10);
}
