// -[DLWRuleResult serverIndex] @ 0x1001be418
unsigned int __cdecl -[DLWRuleResult serverIndex](DLWRuleResult *self, SEL a2)
{
  unsigned __int64 v2; // x0
  int v3; // w9

  v2 = -[DLWRuleResult value](self, "value");
  if ( (v2 & 0x10) != 0 )
    v3 = 63;
  else
    v3 = 15;
  return v3 & (v2 >> 8);
}
