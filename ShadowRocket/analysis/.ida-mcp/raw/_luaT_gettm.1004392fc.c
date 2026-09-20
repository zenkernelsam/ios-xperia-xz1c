// _luaT_gettm @ 0x1004392fc
__int64 *__fastcall luaT_gettm(__int64 a1, char a2, __int64 a3)
{
  __int64 *result; // x0

  result = luaH_getstr(a1, a3);
  if ( !*((_DWORD *)result + 2) )
  {
    *(_BYTE *)(a1 + 10) |= 1 << a2;
    return 0;
  }
  return result;
}
