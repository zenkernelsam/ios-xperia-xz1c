// _jv_parser_new @ 0x1003cc1d8
_DWORD *__fastcall jv_parser_new(__int64 a1)
{
  _DWORD *v2; // x20

  v2 = jv_mem_alloc(0xD0u);
  sub_1003CC210(v2, a1);
  v2[7] = a1;
  return v2;
}
