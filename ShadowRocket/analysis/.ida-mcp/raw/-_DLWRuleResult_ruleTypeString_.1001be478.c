// -[DLWRuleResult ruleTypeString] @ 0x1001be478
id __cdecl -[DLWRuleResult ruleTypeString](DLWRuleResult *self, SEL a2)
{
  unsigned int v2; // w8

  v2 = ((unsigned int)-[DLWRuleResult value](self, "value") & 0xF) - 1;
  if ( v2 > 0xE )
    return CFSTR("FINAL");
  else
    return off_10071DA68[v2];
}
