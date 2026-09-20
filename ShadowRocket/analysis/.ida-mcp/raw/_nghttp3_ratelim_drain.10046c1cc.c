// _nghttp3_ratelim_drain @ 0x10046c1cc
__int64 __fastcall nghttp3_ratelim_drain(unsigned __int64 *a1, unsigned __int64 a2, unsigned __int64 a3)
{
  unsigned __int64 v3; // x8
  unsigned __int64 v4; // x9
  unsigned __int64 v5; // x8
  unsigned __int64 v6; // x10
  unsigned __int64 v7; // x11
  unsigned __int64 v8; // x12
  unsigned __int64 v9; // x9
  unsigned __int64 v10; // x10
  unsigned __int64 v11; // x11
  unsigned __int64 v12; // x9
  unsigned __int64 v13; // x9
  __int64 v14; // x8

  v3 = a1[4];
  v4 = a3 - v3;
  if ( a3 < v3 )
    sub_1005271C8(a1, a2);
  if ( a3 == v3 )
  {
    v5 = a1[2];
  }
  else
  {
    a1[4] = a3;
    v6 = a1[3];
    v7 = ~v6 / v4;
    v5 = *a1;
    v8 = a1[1];
    v9 = v6 + v8 * v4;
    if ( v8 > v7 )
      v9 = -1;
    if ( v5 <= v9 / 0x3B9ACA00 || (v10 = v9 / 0x3B9ACA00, v11 = a1[2], v11 >= v5 - v9 / 0x3B9ACA00) )
    {
      v12 = 0;
      a1[2] = v5;
    }
    else
    {
      v5 = v11 + v10;
      a1[2] = v11 + v10;
      v12 = v9 % 0x3B9ACA00;
    }
    a1[3] = v12;
  }
  v13 = v5 - a2;
  if ( v5 < a2 )
    return 0xFFFFFFFFLL;
  v14 = 0;
  a1[2] = v13;
  return v14;
}
