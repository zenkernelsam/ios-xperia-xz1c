// -[DLWMieruSession nextTrafficPatternWireFragmentLengthForWireLength:remainingLength:] @ 0x10009cc78 size=0x5c
unsigned __int64 __cdecl -[DLWMieruSession nextTrafficPatternWireFragmentLengthForWireLength:remainingLength:](
        DLWMieruSession *self,
        SEL a2,
        unsigned __int64 a3,
        unsigned __int64 a4)
{
  unsigned __int64 v5; // x20
  unsigned __int64 v6; // x8

  v5 = (unsigned __int64)sqrt((double)a3) + 1;
  v6 = (a3 >> 1) - v5;
  if ( a3 >> 1 > v5 )
  {
    if ( a3 >> 1 < v5 )
      v6 = 0;
    if ( v6 >= 0xFFFFFFFE )
      LODWORD(v6) = -2;
    v5 += arc4random_uniform(v6 + 1);
  }
  if ( v5 >= a4 )
    return a4;
  else
    return v5;
}