// -[DLWRuleManager ruleOfIp:resolved:] @ 0x100090fd8
// local variable allocation has failed, the output may be wrong!
// attributes: thunk
id __cdecl -[DLWRuleManager ruleOfIp:resolved:](DLWRuleManager *self, SEL a2, id a3, bool a4)
{
  return -[DLWRuleManager ruleOfHost:resolved:](self, "ruleOfHost:resolved:", a3, a4);
}
