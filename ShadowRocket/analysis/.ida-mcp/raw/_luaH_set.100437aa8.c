// _luaH_set @ 0x100437aa8
__int64 *__fastcall luaH_set(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 *result; // x0

  result = (__int64 *)luaH_get(a2, a3);
  if ( result == &luaO_nilobject_ )
    return (__int64 *)luaH_newkey(a1, a2, a3);
  return result;
}
