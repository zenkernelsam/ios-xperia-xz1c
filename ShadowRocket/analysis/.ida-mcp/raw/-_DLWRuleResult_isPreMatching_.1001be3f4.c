// -[DLWRuleResult isPreMatching] @ 0x1001be3f4
bool __cdecl -[DLWRuleResult isPreMatching](DLWRuleResult *self, SEL a2)
{
  return (~(unsigned __int64)-[DLWRuleResult value](self, "value") & 0x200000020LL) == 0;
}
