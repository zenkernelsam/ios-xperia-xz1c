// _binop_mod @ 0x1003afa98
__int64 __fastcall binop_mod(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  double v8; // d8
  double v9; // d0
  __int64 v10; // x8
  const char *v11; // x4
  double v13; // d0
  __int64 v14; // x9
  __int64 v15; // x23

  if ( (unsigned int)jv_get_kind(a1, a2) != 4 || (unsigned int)jv_get_kind(a3, a4) != 4 )
  {
    v11 = "cannot be divided (remainder)";
    return sub_1003AF4BC(a1, a2, a3, a4, v11);
  }
  v8 = jv_number_value(a1, a2);
  v9 = jv_number_value(a3, a4);
  v10 = (__int64)v9;
  if ( v9 > 9.22337204e18 )
    v10 = 0x7FFFFFFFFFFFFFFFLL;
  if ( v9 < -9.22337204e18 )
    v10 = 0x8000000000000000LL;
  if ( v10 == -1 )
  {
    v13 = 0.0;
  }
  else
  {
    if ( !v10 )
    {
      v11 = "cannot be divided (remainder) because the divisor is zero";
      return sub_1003AF4BC(a1, a2, a3, a4, v11);
    }
    v14 = (__int64)v8;
    if ( v8 > 9.22337204e18 )
      v14 = 0x7FFFFFFFFFFFFFFFLL;
    if ( v8 < -9.22337204e18 )
      v14 = 0x8000000000000000LL;
    v13 = (double)(v14 % v10);
  }
  v15 = jv_number(v13);
  jv_free(a1, a2);
  jv_free(a3, a4);
  return v15;
}
