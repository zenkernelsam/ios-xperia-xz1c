// -[DLWRuleResult isRedirect] @ 0x1001be198
bool __cdecl -[DLWRuleResult isRedirect](DLWRuleResult *self, SEL a2)
{
  unsigned __int16 v2; // w0
  char v3; // w10

  v2 = (unsigned __int16)-[DLWRuleResult value](self, "value");
  v3 = 6;
  if ( (v2 & 0x10) == 0 )
    v3 = 4;
  return (v2 & 0xE) == 0xA && HIBYTE(v2) >> v3 == 1;
}
