// _luaH_getint @ 0x10043817c
__int64 *__fastcall luaH_getint(__int64 a1, __int64 a2)
{
  __int64 *result; // x0
  __int64 v3; // x9

  if ( a2 - 1 < (unsigned __int64)*(unsigned int *)(a1 + 12) )
    return (__int64 *)(*(_QWORD *)(a1 + 16) + 16 * (a2 - 1));
  result = (__int64 *)(*(_QWORD *)(a1 + 24) + 32LL * ((unsigned int)a2 & ~(-1 << *(_BYTE *)(a1 + 11))));
  while ( *((_DWORD *)result + 6) != 19 || result[2] != a2 )
  {
    v3 = *((int *)result + 7);
    result += 4 * v3;
    if ( !(_DWORD)v3 )
      return &luaO_nilobject_;
  }
  return result;
}
