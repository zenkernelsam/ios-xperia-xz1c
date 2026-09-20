// _jv_number_get_literal @ 0x1003c2214
const char *__fastcall jv_number_get_literal(unsigned __int8 a1, __int64 a2)
{
  const char *result; // x0
  __int64 v4; // x0

  if ( (a1 & 0xF) != 4 )
    sub_100523644();
  if ( (a1 & 0xF4) != 0x94 )
    return 0;
  if ( a1 != 148 )
    sub_10052366C();
  if ( (*(_BYTE *)(a2 + 32) & 0x30) != 0 )
    return "null";
  if ( (*(_BYTE *)(a2 + 32) & 0x40) != 0 )
    return 0;
  result = *(const char **)(a2 + 16);
  if ( !result )
  {
    v4 = jv_mem_alloc(*(int *)(a2 + 24) + 15LL);
    *(_QWORD *)(a2 + 16) = v4;
    decNumberToString(a2 + 24, v4);
    return *(const char **)(a2 + 16);
  }
  return result;
}
