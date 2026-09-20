// _jq_util_input_get_current_line @ 0x1003f1a1c
__int64 __fastcall jq_util_input_get_current_line(__int64 a1)
{
  __int64 v1; // x0
  __int64 v2; // x1
  __int64 v4; // [xsp+0h] [xbp-10h] BYREF
  __int64 (__fastcall *v5)(__int64, __int64); // [xsp+8h] [xbp-8h] BYREF

  v4 = 0;
  v5 = 0;
  jq_get_input_cb(a1, &v5, &v4);
  if ( v5 == jq_util_input_next_input_cb )
    return jv_number();
  v1 = jv_string("Unknown input line number");
  return jv_invalid_with_msg(v1, v2);
}
