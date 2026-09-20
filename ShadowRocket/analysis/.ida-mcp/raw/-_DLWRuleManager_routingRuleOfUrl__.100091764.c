// -[DLWRuleManager routingRuleOfUrl:] @ 0x100091764
id __cdecl -[DLWRuleManager routingRuleOfUrl:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  id v6; // x20
  id v7; // x0
  void *v8; // x20

  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUrl:routingResult:](self, "ruleOfUrl:routingResult:", a3, 0));
  v5 = v4;
  if ( v4 )
  {
    if ( (unsigned int)objc_msgSend(v4, "isHeader") )
    {
      v6 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
      objc_msgSend(v5, "setResult:", v6);
      objc_release(v6);
    }
    v7 = objc_retain(v5);
  }
  else
  {
    v7 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
  }
  v8 = v7;
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
