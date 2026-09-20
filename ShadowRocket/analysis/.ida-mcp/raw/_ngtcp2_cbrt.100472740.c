// _ngtcp2_cbrt @ 0x100472740
__int64 __fastcall ngtcp2_cbrt(unsigned __int64 a1)
{
  __int64 v1; // x8
  __int64 v2; // x9
  __int64 v3; // x11
  __int64 v4; // x8
  bool v5; // cc
  __int64 v6; // x8

  v1 = 0;
  v2 = 63;
  do
  {
    v3 = 2 * v1;
    v4 = 3 * v1 * ((2 * v1) | 1);
    v5 = a1 >> v2 > 2 * v4;
    if ( a1 >> v2 <= 2 * v4 )
      v6 = 0;
    else
      v6 = ~(2 * v4) << v2;
    a1 += v6;
    if ( v5 )
      v1 = v3 + 1;
    else
      v1 = v3;
    v2 -= 3;
  }
  while ( v2 );
  if ( a1 <= 6 * v1 * ((2 * v1) | 1uLL) )
    return 2 * v1;
  else
    return 2 * v1 + 1;
}
