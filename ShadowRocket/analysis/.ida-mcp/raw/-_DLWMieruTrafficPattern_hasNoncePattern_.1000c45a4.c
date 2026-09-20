// -[DLWMieruTrafficPattern hasNoncePattern] @ 0x1000c45a4
bool __cdecl -[DLWMieruTrafficPattern hasNoncePattern](DLWMieruTrafficPattern *self, SEL a2)
{
  return -[DLWMieruTrafficPattern nonceType](self, "nonceType") != -1;
}
