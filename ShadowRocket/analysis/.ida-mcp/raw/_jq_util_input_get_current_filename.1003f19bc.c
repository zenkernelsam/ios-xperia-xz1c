// _jq_util_input_get_current_filename @ 0x1003f19bc
__int64 __fastcall jq_util_input_get_current_filename(__int64 a1)
{
  __int64 v1; // x0
  __int64 v2; // x1
  __int64 v4; // [xsp+0h] [xbp-10h] BYREF
  __int64 (__fastcall *v5)(__int64, __int64); // [xsp+8h] [xbp-8h] BYREF

  v4 = 0;
  v5 = 0;
  jq_get_input_cb(a1, &v5, &v4);
  if ( v5 == jq_util_input_next_input_cb )
    return jv_copy(*(_QWORD *)(v4 + 4176), *(_DWORD **)(v4 + 4184));
  v1 = jv_string("Unknown input filename");
  return jv_invalid_with_msg(v1, v2);
}
