// -[DLWRuleResult isResolved] @ 0x1001be2b8
bool __cdecl -[DLWRuleResult isResolved](DLWRuleResult *self, SEL a2)
{
  return (-[DLWRuleResult flags](self, "flags") >> 8) & 1;
}
