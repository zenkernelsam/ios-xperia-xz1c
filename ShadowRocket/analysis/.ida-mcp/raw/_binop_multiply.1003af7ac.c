// _binop_multiply @ 0x1003af7ac
__int64 __fastcall binop_multiply(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  int kind; // w23
  int v9; // w0
  double v10; // d8
  double v11; // d0
  __int64 v12; // x23
  _BOOL4 v15; // w8
  bool v16; // zf
  bool v17; // zf
  __int64 v18; // x23
  __int64 v19; // x24
  double v20; // d8
  double v21; // d0
  __int64 v22; // x2

  kind = jv_get_kind(a1, a2);
  v9 = jv_get_kind(a3, a4);
  if ( kind == 4 && v9 == 4 )
  {
    v10 = jv_number_value(a1, a2);
    v11 = jv_number_value(a3, a4);
    v12 = jv_number(v10 * v11);
    jv_free(a1, a2);
    jv_free(a3, a4);
    return v12;
  }
  else
  {
    v15 = kind == 4 && v9 == 5;
    v16 = v9 == 4 && kind == 5;
    if ( v16 || v15 )
    {
      v17 = kind == 4;
      if ( kind == 4 )
        v18 = a3;
      else
        v18 = a1;
      if ( v17 )
        v19 = a4;
      else
        v19 = a2;
      if ( v17 )
      {
        a3 = a1;
        a4 = a2;
      }
      v20 = jv_number_value(a3, a4);
      jv_free(a3, a4);
      v21 = 2147483650.0;
      if ( v20 < 2147483650.0 )
        v21 = v20;
      if ( v20 < 0.0 )
        v22 = 0xFFFFFFFFLL;
      else
        v22 = (unsigned int)(int)v21;
      return jv_string_repeat(v18, v19, v22);
    }
    else if ( kind == 7 && v9 == 7 )
    {
      return jv_object_merge_recursive(a1, a2, a3, a4);
    }
    else
    {
      return sub_1003AF4BC(a1, a2, a3, a4, "cannot be multiplied");
    }
  }
}
