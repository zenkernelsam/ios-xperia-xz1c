// -[DLWRuleManager ruleOfUrl:] @ 0x1000917e8
id __cdecl -[DLWRuleManager ruleOfUrl:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUrl:routingResult:](self, "ruleOfUrl:routingResult:", v4, 0));
  if ( !v5 )
  {
    v5 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
    objc_msgSend(v5, "setQuery:", v4);
    objc_msgSend(v5, "setValue:", -[DLWRuleManager finalValue](self, "finalValue"));
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
