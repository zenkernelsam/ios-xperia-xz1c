// _ngtcp2_pkt_adjust_pkt_num @ 0x1004902ec
unsigned __int64 __fastcall ngtcp2_pkt_adjust_pkt_num(__int64 a1, __int64 a2, char a3)
{
  unsigned __int64 v3; // x8
  unsigned __int64 v4; // x9

  v3 = 1LL << (8 * a3);
  v4 = (a1 + 1) & -(__int64)v3 | a2;
  if ( v4 + (v3 >> 1) <= a1 + 1 )
  {
    if ( v4 > (v3 ^ 0x3FFFFFFFFFFFFFFFLL) )
      sub_10052B2F0(a1, a2);
    return v4 + v3;
  }
  else
  {
    if ( v4 < v3 || v4 <= (v3 >> 1) + a1 + 1 )
      v3 = 0;
    return v4 - v3;
  }
}
