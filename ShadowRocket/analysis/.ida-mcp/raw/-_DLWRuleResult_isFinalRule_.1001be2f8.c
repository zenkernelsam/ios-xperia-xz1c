// -[DLWRuleResult isFinalRule] @ 0x1001be2f8
bool __cdecl -[DLWRuleResult isFinalRule](DLWRuleResult *self, SEL a2)
{
  return (-[DLWRuleResult value](self, "value") & 0xF) == 7;
}
