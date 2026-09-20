// -[DLWRuleResult isFinal] @ 0x1001be218
bool __cdecl -[DLWRuleResult isFinal](DLWRuleResult *self, SEL a2)
{
  unsigned __int16 v2; // w0
  char v3; // w10

  v2 = (unsigned __int16)-[DLWRuleResult value](self, "value");
  v3 = 6;
  if ( (v2 & 0x10) == 0 )
    v3 = 4;
  return (v2 & 0xF) == 7 && HIBYTE(v2) >> v3 != 2;
}
