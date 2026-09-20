// _jvp_number_cmp @ 0x1003c26cc
__int64 __fastcall jvp_number_cmp(unsigned __int8 a1, __int64 a2, unsigned __int8 a3, __int64 a4)
{
  __int64 v7; // x0
  double v11; // d8
  double v12; // d0
  int v13; // [xsp+0h] [xbp-40h] BYREF
  char v14; // [xsp+8h] [xbp-38h]
  __int16 v15; // [xsp+Ah] [xbp-36h]

  if ( (a1 & 0xF) != 4 )
    sub_10052377C();
  if ( (a3 & 0xF) != 4 )
    sub_1005237A4();
  if ( a1 == 148 && (a3 & 0xF4) == 0x94 )
  {
    if ( a1 != 148 )
      sub_1005236E4();
    if ( a3 != 148 )
      sub_1005236E4();
    v7 = sub_1003C2578();
    decNumberCompare((__int64)&v13, a2 + 24, a4 + 24, v7);
    if ( (v14 & 0x70) == 0 && v13 == 1 && v15 == 0 )
      return 0;
    else
      return (v14 >> 7) | 1u;
  }
  else
  {
    v11 = jv_number_value(a1, a2);
    v12 = jv_number_value(a3, a4);
    if ( v11 < v12 )
      return 0xFFFFFFFFLL;
    else
      return v11 != v12;
  }
}
