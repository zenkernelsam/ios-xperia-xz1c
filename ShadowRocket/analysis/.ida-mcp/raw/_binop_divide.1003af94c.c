// _binop_divide @ 0x1003af94c
__int64 __fastcall binop_divide(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  const char *v8; // x4
  double v10; // d8
  double v11; // d0
  __int64 v12; // x23

  if ( (unsigned int)jv_get_kind(a1, a2) != 4 || (unsigned int)jv_get_kind(a3, a4) != 4 )
  {
    if ( (unsigned int)jv_get_kind(a1, a2) == 5 && (unsigned int)jv_get_kind(a3, a4) == 5 )
      return jv_string_split(a1, a2, a3, a4);
    v8 = "cannot be divided";
    return sub_1003AF4BC(a1, a2, a3, a4, v8);
  }
  if ( jv_number_value(a3, a4) == 0.0 )
  {
    v8 = "cannot be divided because the divisor is zero";
    return sub_1003AF4BC(a1, a2, a3, a4, v8);
  }
  v10 = jv_number_value(a1, a2);
  v11 = jv_number_value(a3, a4);
  v12 = jv_number(v10 / v11);
  jv_free(a1, a2);
  jv_free(a3, a4);
  return v12;
}
