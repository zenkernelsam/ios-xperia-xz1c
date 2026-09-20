// _luaH_getstr @ 0x1004381e4
__int64 *__fastcall luaH_getstr(__int64 a1, __int64 a2)
{
  __int64 *result; // x0
  __int64 v3; // x9

  result = (__int64 *)(*(_QWORD *)(a1 + 24) + 32LL * (*(_DWORD *)(a2 + 12) & (unsigned int)~(-1 << *(_BYTE *)(a1 + 11))));
  while ( *((_DWORD *)result + 6) != 68 || result[2] != a2 )
  {
    v3 = *((int *)result + 7);
    result += 4 * v3;
    if ( !(_DWORD)v3 )
      return &luaO_nilobject_;
  }
  return result;
}
