// -[DLWRuleResult isRoutingRule] @ 0x1001be338
bool __cdecl -[DLWRuleResult isRoutingRule](DLWRuleResult *self, SEL a2)
{
  return -[DLWRuleResult ruleType](self, "ruleType") == 13;
}
