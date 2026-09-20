// _jq_format_error @ 0x1003c112c
__int64 __fastcall jq_format_error(__int64 a1, __int64 a2)
{
  __int64 v2; // x19
  __int64 msg; // x20
  __int64 v4; // x0
  __int64 v5; // x1
  __int64 v6; // x19
  __int64 v7; // x1
  __int64 v8; // x20
  __int64 kind; // x0
  __int64 v10; // x0
  __int64 v11; // x1
  size_t v12; // x0
  __int64 v14; // x0
  __int64 v15; // x1
  const char *v16; // x0

  v2 = a2;
  msg = a1;
  while ( 1 )
  {
    if ( (unsigned int)jv_get_kind(a1, a2) == 1
      || !(unsigned int)jv_get_kind(msg, v2) && (v4 = jv_copy(msg, v2), !(unsigned int)jv_invalid_has_msg(v4)) )
    {
      jv_free(msg, v2);
      v12 = fwrite("jq: error: out of memory\n", 0x19u, 1u, __stderrp);
      return jv_null(v12);
    }
    if ( (unsigned int)jv_get_kind(msg, v2) == 5 )
      return msg;
    if ( !(unsigned int)jv_get_kind(msg, v2) )
    {
      msg = jv_invalid_get_msg(msg);
      v2 = v5;
    }
    if ( (unsigned int)jv_get_kind(msg, v2) != 1 )
      break;
LABEL_15:
    a1 = msg;
    a2 = v2;
  }
  if ( !(unsigned int)jv_get_kind(msg, v2) )
  {
    v10 = jv_invalid_get_msg(msg);
    goto LABEL_14;
  }
  if ( (unsigned int)jv_get_kind(msg, v2) == 5 )
  {
    v14 = msg;
    v15 = v2;
    goto LABEL_20;
  }
  v6 = jv_dump_string(msg);
  v8 = v7;
  kind = jv_get_kind(v6, v7);
  if ( (_DWORD)kind != 5 )
  {
    v10 = jv_null(kind);
LABEL_14:
    msg = v10;
    v2 = v11;
    goto LABEL_15;
  }
  v14 = v6;
  v15 = v8;
LABEL_20:
  v16 = (const char *)jv_string_value(v14, v15);
  return jv_string_fmt("jq: error: %s", v16);
}
