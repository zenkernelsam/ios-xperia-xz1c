// -[DLWRuleResult needsResolve] @ 0x1001be258
bool __cdecl -[DLWRuleResult needsResolve](DLWRuleResult *self, SEL a2)
{
  unsigned __int16 v3; // w0
  char v4; // w10

  if ( (-[DLWRuleResult flags](self, "flags") & 4) != 0 )
    return 1;
  v3 = (unsigned __int16)-[DLWRuleResult value](self, "value");
  v4 = 6;
  if ( (v3 & 0x10) == 0 )
    v4 = 4;
  return (v3 & 0xF) == 7 && HIBYTE(v3) >> v4 != 2;
}
