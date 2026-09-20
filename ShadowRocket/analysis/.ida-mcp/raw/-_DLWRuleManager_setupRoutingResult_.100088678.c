// -[DLWRuleManager setupRoutingResult] @ 0x100088678
void __cdecl -[DLWRuleManager setupRoutingResult](DLWRuleManager *self, SEL a2)
{
  signed __int64 v3; // x20
  __int64 v4; // x1
  void *v5; // x0
  void *v6; // x21
  __int64 v7; // x2

  v3 = -[DLWRuleManager routingType](self, "routingType");
  v5 = (void *)objc_opt_new(&OBJC_CLASS___DLWRuleResult, v4);
  v6 = v5;
  if ( v3 == 1 )
    v7 = 29;
  else
    v7 = 77;
  objc_msgSend(v5, "setValue:", v7);
  -[DLWRuleManager setRoutingResult:](self, "setRoutingResult:", v6);
  objc_release(v6);
}
