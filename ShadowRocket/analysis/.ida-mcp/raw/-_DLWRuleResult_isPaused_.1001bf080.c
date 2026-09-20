// -[DLWRuleResult isPaused] @ 0x1001bf080
bool __cdecl -[DLWRuleResult isPaused](DLWRuleResult *self, SEL a2)
{
  return (-[DLWRuleResult flags](self, "flags") >> 3) & 1;
}
