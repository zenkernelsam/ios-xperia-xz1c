// _jv_string_append_buf @ 0x1003c4118
__int64 __fastcall jv_string_append_buf(__int64 a1, __int64 a2, char *a3, size_t a4)
{
  unsigned __int8 v9; // w2
  __int64 v10; // x1

  if ( (unsigned int)jvp_utf8_is_valid(a3, &a3[(int)a4]) )
    return sub_1003C38CC(a1, a2, a3, a4);
  v9 = sub_1003C3394(a3, a4);
  return jv_string_concat(a1, a2, v9, v10);
}
