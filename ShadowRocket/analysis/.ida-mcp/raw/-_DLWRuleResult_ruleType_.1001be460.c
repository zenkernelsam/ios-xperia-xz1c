// -[DLWRuleResult ruleType] @ 0x1001be460
unsigned __int8 __cdecl -[DLWRuleResult ruleType](DLWRuleResult *self, SEL a2)
{
  return (unsigned __int8)-[DLWRuleResult value](self, "value") & 0xF;
}
