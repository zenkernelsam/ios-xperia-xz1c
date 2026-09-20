// _binop_plus @ 0x1003af298
__int64 __fastcall binop_plus(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  double v9; // d8
  double v10; // d0
  __int64 v11; // x23

  if ( (unsigned int)jv_get_kind(a1, a2) == 1 )
  {
    jv_free(a1, a2);
    return a3;
  }
  if ( (unsigned int)jv_get_kind(a3, a4) == 1 )
  {
    jv_free(a3, a4);
    return a1;
  }
  if ( (unsigned int)jv_get_kind(a1, a2) == 4 && (unsigned int)jv_get_kind(a3, a4) == 4 )
  {
    v9 = jv_number_value(a1, a2);
    v10 = jv_number_value(a3, a4);
    v11 = jv_number(v9 + v10);
    jv_free(a1, a2);
    jv_free(a3, a4);
    return v11;
  }
  else if ( (unsigned int)jv_get_kind(a1, a2) == 5 && (unsigned int)jv_get_kind(a3, a4) == 5 )
  {
    return jv_string_concat(a1, a2, a3, a4);
  }
  else if ( (unsigned int)jv_get_kind(a1, a2) == 6 && (unsigned int)jv_get_kind(a3, a4) == 6 )
  {
    return jv_array_concat(a1, a2, a3, a4);
  }
  else if ( (unsigned int)jv_get_kind(a1, a2) == 7 && (unsigned int)jv_get_kind(a3, a4) == 7 )
  {
    return jv_object_merge(a1, a2, a3, a4);
  }
  else
  {
    return sub_1003AF4BC(a1, a2, a3, a4, "cannot be added");
  }
}
