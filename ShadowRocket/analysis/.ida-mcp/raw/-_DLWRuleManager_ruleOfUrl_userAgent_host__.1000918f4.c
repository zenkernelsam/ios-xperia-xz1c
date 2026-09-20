// -[DLWRuleManager ruleOfUrl:userAgent:host:] @ 0x1000918f4
id __cdecl -[DLWRuleManager ruleOfUrl:userAgent:host:](DLWRuleManager *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  id v11; // x23
  id v12; // x0
  void *v13; // x22
  id v14; // x24
  id v15; // x0

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  if ( (void *)-[DLWRuleManager routingType](self, "routingType") != (void *)1
    && (void *)-[DLWRuleManager routingType](self, "routingType") != (void *)2 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUrl:routingResult:](self, "ruleOfUrl:routingResult:", v8, 0));
    v13 = v12;
    if ( v12 )
    {
      if ( ((unsigned int)objc_msgSend(v12, "isHeader") & 1) == 0 )
      {
        v11 = objc_retain(v13);
        goto LABEL_10;
      }
      v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUserAgent:host:](self, "ruleOfUserAgent:host:", v9, v10));
      objc_msgSend(v13, "setResult:", v14);
      v15 = objc_retain(v13);
    }
    else
    {
      v15 = objc_retain(objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUserAgent:host:](self, "ruleOfUserAgent:host:", v9, v10)));
      v14 = v15;
    }
    v11 = v15;
    objc_release(v14);
LABEL_10:
    objc_release(v13);
    goto LABEL_11;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingRuleOfUrl:](self, "routingRuleOfUrl:", v8));
LABEL_11:
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}
