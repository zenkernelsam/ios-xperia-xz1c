// _jv_string @ 0x1003c2bc0
__int64 __fastcall jv_string(const char *a1)
{
  size_t v2; // x1

  v2 = strlen(a1);
  return jv_string_sized(a1, v2);
}
