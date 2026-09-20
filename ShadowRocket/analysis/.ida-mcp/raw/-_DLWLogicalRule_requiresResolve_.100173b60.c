// -[DLWLogicalRule requiresResolve] @ 0x100173b60
bool __cdecl -[DLWLogicalRule requiresResolve](DLWLogicalRule *self, SEL a2)
{
  unsigned __int16 v2; // w0
  char v3; // w9

  v2 = (unsigned __int16)-[DLWLogicalRule value](self, "value");
  v3 = 6;
  if ( (v2 & 0x10) == 0 )
    v3 = 4;
  return HIBYTE(v2) >> v3 > 2u;
}
