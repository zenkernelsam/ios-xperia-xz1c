// -[DLWRuleResult isForceRemoteDNS] @ 0x1001bdfec
bool __cdecl -[DLWRuleResult isForceRemoteDNS](DLWRuleResult *self, SEL a2)
{
  unsigned __int16 v2; // w0
  bool v4; // w8

  v2 = (unsigned __int16)-[DLWRuleResult value](self, "value");
  v4 = (v2 & 0xC000) == 0x8000 || (v2 & 0xF) != 7;
  return (v2 & 0x10) != 0 && v4;
}
