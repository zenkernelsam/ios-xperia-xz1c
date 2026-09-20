// -[DLWRuleResult isIpRule] @ 0x1001be3d0
bool __cdecl -[DLWRuleResult isIpRule](DLWRuleResult *self, SEL a2)
{
  return (0x260u >> ((unsigned __int8)-[DLWRuleResult value](self, "value") & 0xF)) & 1;
}
