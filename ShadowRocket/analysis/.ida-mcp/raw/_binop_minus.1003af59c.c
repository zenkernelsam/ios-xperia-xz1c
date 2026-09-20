// _binop_minus @ 0x1003af59c
__int64 __fastcall binop_minus(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  double v6; // d8
  double v7; // d0
  __int64 v8; // x23
  __int64 v9; // x1
  __int64 v10; // x24
  __int64 v11; // x0
  int i; // w26
  __int64 v13; // x0
  __int64 v14; // x27
  __int64 v15; // x1
  __int64 v16; // x28
  __int64 v17; // x0
  int v18; // w0
  int v19; // w25
  int v20; // w21
  __int64 v21; // x0
  __int64 v22; // x0
  __int64 v23; // x0
  __int64 v24; // x1
  __int64 v25; // x1
  int v27; // [xsp+4h] [xbp-7Ch]
  __int64 v28; // [xsp+8h] [xbp-78h]

  if ( (unsigned int)jv_get_kind(a1, a2) == 4 && (unsigned int)jv_get_kind(a3, a4) == 4 )
  {
    v6 = jv_number_value(a1, a2);
    v7 = jv_number_value(a3, a4);
    v8 = jv_number(v6 - v7);
    jv_free(a1, a2);
    jv_free(a3, a4);
  }
  else if ( (unsigned int)jv_get_kind(a1, a2) == 6 && (unsigned int)jv_get_kind(a3, a4) == 6 )
  {
    v28 = jv_array();
    v10 = v9;
    v11 = jv_copy(a1, a2);
    v27 = jv_array_length(v11);
    if ( v27 >= 1 )
    {
      for ( i = 0; i != v27; ++i )
      {
        v13 = jv_copy(a1, a2);
        v14 = jv_array_get(v13);
        v16 = v15;
        v17 = jv_copy(a3, a4);
        v18 = jv_array_length(v17);
        if ( v18 < 1 )
        {
LABEL_12:
          v23 = jv_copy(v14, v16);
          v28 = jv_array_append(v28, v10, v23, v24);
          v10 = v25;
        }
        else
        {
          v19 = v18;
          v20 = 0;
          while ( 1 )
          {
            v21 = jv_copy(a3, a4);
            jv_array_get(v21);
            v22 = jv_copy(v14, v16);
            if ( (unsigned int)jv_equal(v22) )
              break;
            if ( v19 == ++v20 )
              goto LABEL_12;
          }
        }
        jv_free(v14, v16);
      }
    }
    jv_free(a1, a2);
    jv_free(a3, a4);
    return v28;
  }
  else
  {
    return sub_1003AF4BC(a1, a2, a3, a4, "cannot be subtracted");
  }
  return v8;
}
