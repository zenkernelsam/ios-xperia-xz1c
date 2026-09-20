// _lua_compare @ 0x10041eabc
__int64 __fastcall lua_compare(__int64 a1, __int64 a2, __int64 a3, int a4)
{
  __int64 *v7; // x21
  __int64 *v8; // x0

  v7 = (__int64 *)sub_10041E7F8(a1, a2);
  v8 = (__int64 *)sub_10041E7F8(a1, a3);
  if ( v7 == &luaO_nilobject_ || v8 == &luaO_nilobject_ )
    return 0;
  if ( a4 == 2 )
    return luaV_lessequal(a1, v7, v8);
  if ( a4 != 1 )
  {
    if ( !a4 )
      return luaV_equalobj(a1, v7, v8);
    return 0;
  }
  return luaV_lessthan(a1, v7, v8);
}
