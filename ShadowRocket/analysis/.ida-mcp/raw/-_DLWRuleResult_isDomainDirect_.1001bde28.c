// -[DLWRuleResult isDomainDirect] @ 0x1001bde28
bool __cdecl -[DLWRuleResult isDomainDirect](DLWRuleResult *self, SEL a2)
{
  unsigned int v2; // w0

  v2 = (unsigned int)-[DLWRuleResult value](self, "value");
  return ((v2 & 0xF) != 7) & (v2 >> 6);
}
