// _expand_path @ 0x1003f15b8
__int64 __fastcall expand_path(__int64 a1, _DWORD *a2)
{
  __int64 v3; // x20
  __int64 v4; // x23
  unsigned __int8 v5; // w0
  __int64 v6; // x1
  __int64 home; // x21
  _QWORD *v8; // x1
  _QWORD *v9; // x22
  const char *v10; // x0
  __int64 v11; // x0
  __int64 msg; // x0
  __int64 v13; // x1
  const char *v14; // x0
  __int64 v15; // x0
  __int64 v16; // x1
  __int64 v17; // x23

  v3 = a1;
  if ( (unsigned int)jv_get_kind(a1) != 5 )
    sub_100524BD0();
  v4 = jv_string_value(v3, (__int64)a2);
  v5 = jv_copy(v3, a2);
  if ( (int)jv_string_length_bytes(v5, v6) >= 2 && *(_BYTE *)v4 == 126 && *(_BYTE *)(v4 + 1) == 47 )
  {
    home = get_home();
    v9 = v8;
    if ( (unsigned int)jv_get_kind(home) )
    {
      v10 = (const char *)jv_string_value(home, (__int64)v9);
      v11 = jv_string_fmt("%s/%s", v10, (const char *)(v4 + 2));
    }
    else
    {
      msg = jv_invalid_get_msg(home, (__int64)v9);
      LOBYTE(home) = msg;
      v9 = (_QWORD *)v13;
      v14 = (const char *)jv_string_value(msg, v13);
      v15 = jv_string_fmt("Could not expand %s. (%s)", (const char *)v4, v14);
      v11 = jv_invalid_with_msg(v15, v16);
    }
    v17 = v11;
    jv_free(home, v9);
    jv_free(v3, a2);
    return v17;
  }
  return v3;
}
