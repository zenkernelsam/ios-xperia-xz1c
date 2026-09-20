// _vless_enc_rand_between @ 0x1004cbd50
__int64 __fastcall vless_enc_rand_between(__int64 a1, __int64 a2)
{
  __int64 v2; // x19
  __int64 v3; // x8
  unsigned __int64 v4; // x20
  unsigned __int64 v6; // [xsp+8h] [xbp-28h] BYREF

  v2 = a1;
  if ( a1 != a2 )
  {
    if ( a2 <= a1 )
      v3 = a1;
    else
      v3 = a2;
    if ( a2 < a1 )
      v2 = a2;
    v4 = v3 - v2 + 1;
    v6 = 0;
    while ( (unsigned int)sub_1002E7330(&v6, 8) == 1 )
    {
      if ( v6 < 0xFFFFFFFFFFFFFFFFLL / v4 * v4 )
      {
        v2 += v6 % v4;
        return v2;
      }
    }
  }
  return v2;
}
