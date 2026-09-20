// _jv_string_append_str @ 0x1003c4194
__int64 __fastcall jv_string_append_str(__int64 a1, __int64 a2, char *__s)
{
  size_t v6; // x3

  v6 = strlen(__s);
  return jv_string_append_buf(a1, a2, __s, v6);
}
