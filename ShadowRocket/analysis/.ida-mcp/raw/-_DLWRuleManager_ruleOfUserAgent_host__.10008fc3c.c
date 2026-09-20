// -[DLWRuleManager ruleOfUserAgent:host:] @ 0x10008fc3c
id __cdecl -[DLWRuleManager ruleOfUserAgent:host:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSArray *v8; // x22
  NSUInteger v9; // x23
  NSArray *v10; // x23
  id v11; // x22
  void *v12; // x23
  unsigned int v13; // w24
  void *v14; // x0
  id v15; // x21
  unsigned __int8 v16; // w8
  unsigned int v17; // w23
  unsigned int v18; // w8
  unsigned __int8 v19; // w8
  unsigned int v20; // w23
  unsigned int v21; // w8

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfHost:resolved:](self, "ruleOfHost:resolved:", a4, 0));
  if ( objc_msgSend(v6, "length") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager userAgents](self, "userAgents"));
    v9 = -[NSArray count](v8, "count");
    objc_release(v8);
    if ( v9 )
    {
      if ( ((unsigned int)objc_msgSend(v7, "isFinalRule") & 1) == 0 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager userAgents](self, "userAgents"));
        v11 = objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v10, "firstObject"));
        objc_release(v10);
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "lastObject"));
        v13 = (unsigned int)objc_msgSend(v12, "longLongValue");
        objc_release(v12);
        if ( (unsigned int)objc_msgSend(v7, "order") < HIWORD(v13) )
        {
          v14 = v7;
LABEL_15:
          v15 = objc_retain(v14);
          objc_release(v11);
          goto LABEL_16;
        }
        objc_release(v11);
      }
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUserAgent:](self, "ruleOfUserAgent:", v6));
      v16 = (unsigned __int8)objc_msgSend(v11, "isFinalRule");
      v14 = v7;
      if ( (v16 & 1) == 0 )
      {
        if ( ((unsigned int)objc_msgSend(v7, "isFinalRule") & 1) != 0
          || !(unsigned int)objc_msgSend(v7, "order")
          || (v17 = (unsigned int)objc_msgSend(v11, "order"),
              v18 = (unsigned int)objc_msgSend(v7, "order"),
              v14 = v7,
              v17 < v18) )
        {
          v19 = (unsigned __int8)objc_msgSend(v7, "flags");
          v14 = v11;
          if ( (v19 & 2) != 0 )
          {
            v20 = (unsigned int)objc_msgSend(v11, "order");
            v21 = -[DLWRuleManager minCidrValue](self, "minCidrValue");
            v14 = v11;
            if ( v21 < v20 )
            {
              objc_msgSend(v11, "setFlags:", (unsigned int)objc_msgSend(v11, "flags") | 4);
              v14 = v11;
            }
          }
        }
      }
      goto LABEL_15;
    }
  }
  v15 = objc_retain(v7);
LABEL_16:
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v15);
}
