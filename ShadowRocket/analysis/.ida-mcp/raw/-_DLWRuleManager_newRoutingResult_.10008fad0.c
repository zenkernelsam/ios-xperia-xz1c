// -[DLWRuleManager newRoutingResult] @ 0x10008fad0
id __cdecl -[DLWRuleManager newRoutingResult](DLWRuleManager *self, SEL a2)
{
  DLWRuleResult *v3; // x19
  id v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingResult](self, "routingResult"));
  if ( v3 )
  {
    v4 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
    objc_msgSend(v4, "setValue:", -[DLWRuleResult value](v3, "value"));
  }
  else
  {
    v4 = 0;
  }
  objc_release(v3);
  return v4;
}
