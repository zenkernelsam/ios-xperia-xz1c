// _jv_parse_sized_custom_flags @ 0x1003cd078
__int64 __fastcall jv_parse_sized_custom_flags(unsigned __int8 *a1, int a2, __int64 a3)
{
  __int64 v5; // x23
  _DWORD *v6; // x1
  _DWORD *v7; // x22
  __int64 v8; // x20
  _DWORD *v9; // x1
  _DWORD *v10; // x21
  const char *v11; // x0
  unsigned __int8 v12; // w0
  _QWORD *v13; // x1
  __int64 v14; // x0
  __int64 v15; // x1
  _DWORD *v16; // x1
  unsigned __int8 v17; // w0
  _QWORD *v18; // x1
  unsigned __int8 v19; // w0
  _QWORD *v20; // x1
  __int64 msg; // x0
  unsigned __int8 v22; // w22
  __int64 v23; // x1
  _QWORD *v24; // x23
  const char *v25; // x0
  __int64 v26; // x0
  __int64 v27; // x1
  __int64 v29[26]; // [xsp+10h] [xbp-100h] BYREF

  sub_1003CC210(v29, a3);
  jv_parser_set_buf((__int64)v29, a1, a2, 0);
  v5 = jv_parser_next(v29);
  v7 = v6;
  if ( !(unsigned int)jv_get_kind(v5) )
  {
    v12 = jv_copy(v5, v7);
    if ( !jv_invalid_has_msg(v12, v13) )
    {
      jv_free(v5, v7);
      v11 = "Expected JSON value";
      goto LABEL_6;
    }
LABEL_10:
    v8 = v5;
    v10 = v7;
    goto LABEL_11;
  }
  v8 = jv_parser_next(v29);
  v10 = v9;
  if ( !(unsigned int)jv_get_kind(v8) )
  {
    v17 = jv_copy(v8, v10);
    if ( jv_invalid_has_msg(v17, v18) )
    {
      jv_free(v5, v7);
      goto LABEL_11;
    }
    jv_free(v8, v10);
    goto LABEL_10;
  }
  jv_free(v5, v7);
  jv_free(v8, v10);
  v11 = "Unexpected extra JSON values";
LABEL_6:
  v14 = jv_string(v11);
  v8 = jv_invalid_with_msg(v14, v15);
  v10 = v16;
LABEL_11:
  sub_1003CC2D0(v29);
  if ( !(unsigned int)jv_get_kind(v8) )
  {
    v19 = jv_copy(v8, v10);
    if ( jv_invalid_has_msg(v19, v20) )
    {
      msg = jv_invalid_get_msg(v8, (__int64)v10);
      v22 = msg;
      v24 = (_QWORD *)v23;
      v25 = (const char *)jv_string_value(msg, v23);
      v26 = jv_string_fmt("%s (while parsing '%s')", v25, (const char *)a1);
      v8 = jv_invalid_with_msg(v26, v27);
      jv_free(v22, v24);
    }
  }
  return v8;
}
