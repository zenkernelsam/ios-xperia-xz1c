// -[DLWRuleResult isUrlRule] @ 0x1001be318
bool __cdecl -[DLWRuleResult isUrlRule](DLWRuleResult *self, SEL a2)
{
  return (-[DLWRuleResult value](self, "value") & 0xE) == 10;
}
