// _jv_has @ 0x1003c6480
__int64 __fastcall jv_has(__int64 a1, _QWORD *a2, char a3, _QWORD *a4)
{
  char v9; // w19
  _QWORD *v10; // x1
  _QWORD *v11; // x20
  _BOOL4 v12; // w0
  __int64 v13; // x21
  unsigned __int8 v14; // w0
  _QWORD *v15; // x1
  __int64 kind; // x0
  __int64 v17; // x1
  char *v18; // x23
  __int64 v19; // x0
  __int64 v20; // x1
  char *v21; // x0
  __int64 v22; // x0
  __int64 v23; // x1
  __int64 v24; // x23
  char v25; // w23
  _QWORD *v26; // x1
  _QWORD *v27; // x24
  _BOOL4 v28; // w0

  if ( !(unsigned int)jv_get_kind(a1) )
    sub_100524284();
  if ( !(unsigned int)jv_get_kind(a3) )
    sub_10052425C();
  if ( (unsigned int)jv_get_kind(a1) == 1 )
  {
    jv_free(a1, a2);
    jv_free(a3, a4);
    return jv_false();
  }
  if ( (unsigned int)jv_get_kind(a1) == 7 && (unsigned int)jv_get_kind(a3) == 5 )
  {
    v9 = jv_object_get(a1, a2, a3, a4);
    v11 = v10;
    v12 = jv_get_kind(v9) != 0;
    v13 = jv_bool(v12);
    v14 = v9;
    v15 = v11;
  }
  else
  {
    if ( (unsigned int)jv_get_kind(a1) != 6 || (unsigned int)jv_get_kind(a3) != 4 )
    {
      kind = jv_get_kind(a1);
      v18 = jv_kind_name(kind, v17);
      v19 = jv_get_kind(a3);
      v21 = jv_kind_name(v19, v20);
      v22 = jv_string_fmt("Cannot check whether %s has a %s key", v18, v21);
      v24 = jv_invalid_with_msg(v22, v23);
      jv_free(a1, a2);
      jv_free(a3, a4);
      return v24;
    }
    if ( jvp_number_is_nan(a3, (__int64)a4) )
    {
      jv_free(a1, a2);
      v13 = jv_false();
    }
    else
    {
      jv_number_value(a3, (__int64)a4);
      v25 = jv_array_get(a1, a2);
      v27 = v26;
      v28 = jv_get_kind(v25) != 0;
      v13 = jv_bool(v28);
      jv_free(v25, v27);
    }
    v14 = a3;
    v15 = a4;
  }
  jv_free(v14, v15);
  return v13;
}
