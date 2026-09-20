// -[DLWMieruTrafficPattern hexNibbleValue:] @ 0x1000c576c
int __cdecl -[DLWMieruTrafficPattern hexNibbleValue:](DLWMieruTrafficPattern *self, SEL a2, unsigned __int16 a3)
{
  int v3; // w10
  int v4; // w9

  if ( (unsigned int)(a3 - 65) >= 6 )
    v3 = -1;
  else
    v3 = a3 - 55;
  if ( (unsigned int)(a3 - 97) <= 5 )
    v4 = a3 - 87;
  else
    v4 = v3;
  if ( (unsigned int)(a3 - 48) <= 9 )
    return a3 - 48;
  else
    return v4;
}
