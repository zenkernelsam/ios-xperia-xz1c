// _jv_string_append_codepoint @ 0x1003c3c48
__int64 __fastcall jv_string_append_codepoint(int a1, int a2, __int64 a3)
{
  size_t v5; // x0
  _BYTE __src[5]; // [xsp+Bh] [xbp-15h] BYREF

  v5 = jvp_utf8_encode(a3, __src);
  return sub_1003C38CC(a1, a2, __src, v5);
}
