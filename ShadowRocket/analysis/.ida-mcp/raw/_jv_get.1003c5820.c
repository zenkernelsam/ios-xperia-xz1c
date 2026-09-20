// _jv_get @ 0x1003c5820
unsigned __int64 __fastcall jv_get(__int64 a1, _QWORD *a2, unsigned __int64 a3, _QWORD *a4)
{
  __int64 v7; // x20
  _QWORD *v8; // x1
  _QWORD *v9; // x19
  unsigned __int8 v10; // w0
  _QWORD *v11; // x1
  __int64 v12; // x0
  __int64 v13; // x21
  __int64 v15; // x0
  unsigned __int8 v17; // w0
  __int64 v18; // x1
  __int64 kind; // x0
  __int64 v20; // x1
  __int64 v21; // x0
  __int64 v22; // x1
  __int64 v23; // x0
  __int64 v24; // x1
  __int64 v25; // x0
  __int64 v26; // x1
  __int64 v27; // x23
  double v28; // d8
  double v29; // d0
  unsigned __int64 v30; // x0
  _QWORD *v31; // x1
  _QWORD *v32; // x1
  int v33; // [xsp+18h] [xbp-48h]
  int v34; // [xsp+1Ch] [xbp-44h]

  v7 = a1;
  if ( (unsigned int)jv_get_kind(a1) == 7 && (unsigned int)jv_get_kind(a3) == 5 )
  {
    v7 = jv_object_get(v7, a2, a3, a4);
    v9 = v8;
    if ( !(unsigned int)jv_get_kind(v7) )
    {
      v10 = v7;
      v11 = v9;
LABEL_26:
      jv_free(v10, v11);
      return jv_null();
    }
    return v7;
  }
  if ( (unsigned int)jv_get_kind(v7) == 6 && (unsigned int)jv_get_kind(a3) == 4 )
  {
    if ( !jvp_number_is_nan(a3, (__int64)a4) )
    {
      v28 = jv_number_value(a3, (__int64)a4);
      if ( jvp_number_is_nan(a3, (__int64)a4) )
        goto LABEL_34;
      v29 = -2147483650.0;
      if ( v28 >= -2147483650.0 )
        v29 = v28;
      if ( v29 > 2147483650.0 )
        v29 = 2147483650.0;
      if ( (int)v29 < 0 )
      {
        v30 = jv_copy(v7, a2);
        jv_array_length(v30, v31);
      }
      v7 = jv_array_get(v7, a2);
      a2 = v32;
      if ( (unsigned int)jv_get_kind(v7) )
        goto LABEL_35;
    }
    jv_free(v7, a2);
LABEL_34:
    v7 = jv_null();
LABEL_35:
    jv_free(a3, a4);
    return v7;
  }
  if ( (unsigned int)jv_get_kind(v7) == 6 && (unsigned int)jv_get_kind(a3) == 7 )
  {
    v12 = jv_copy(v7, a2);
    v13 = sub_1003C5C38(v12);
    if ( (unsigned int)jv_get_kind(v13) == 3 )
      return jv_array_slice(v7, a2, v34, v33);
    goto LABEL_30;
  }
  if ( (unsigned int)jv_get_kind(v7) == 5 && (unsigned int)jv_get_kind(a3) == 7 )
  {
    v15 = jv_copy(v7, a2);
    v13 = sub_1003C5C38(v15);
    if ( (unsigned int)jv_get_kind(v13) == 3 )
      return jv_string_slice(v7, a2, v34, v33);
LABEL_30:
    jv_free(v7, a2);
    return v13;
  }
  if ( (unsigned int)jv_get_kind(v7) == 6 && (unsigned int)jv_get_kind(a3) == 6 )
    return jv_array_indexes(v7, a2, a3, a4);
  if ( (unsigned int)jv_get_kind(v7) == 1
    && ((unsigned int)jv_get_kind(a3) == 5 || (unsigned int)jv_get_kind(a3) == 4 || (unsigned int)jv_get_kind(a3) == 7) )
  {
    jv_free(v7, a2);
    v10 = a3;
    v11 = a4;
    goto LABEL_26;
  }
  if ( (unsigned int)jv_get_kind(a3) == 5 && (v17 = jv_copy(a3, a4), (int)jv_string_length_bytes(v17, v18) <= 29) )
  {
    kind = jv_get_kind(v7);
    jv_kind_name(kind, v20);
    jv_string_value(a3, (__int64)a4);
    v21 = jv_string_fmt("Cannot index %s with string \"%s\"");
  }
  else
  {
    v23 = jv_get_kind(v7);
    jv_kind_name(v23, v24);
    v25 = jv_get_kind(a3);
    jv_kind_name(v25, v26);
    v21 = jv_string_fmt("Cannot index %s with %s");
  }
  v27 = jv_invalid_with_msg(v21, v22);
  jv_free(v7, a2);
  jv_free(a3, a4);
  return v27;
}
