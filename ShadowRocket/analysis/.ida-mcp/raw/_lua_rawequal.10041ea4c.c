// _lua_rawequal @ 0x10041ea4c
__int64 __fastcall lua_rawequal(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 *v5; // x19
  __int64 *v6; // x0

  v5 = (__int64 *)sub_10041E7F8(a1, a2);
  v6 = (__int64 *)sub_10041E7F8(a1, a3);
  if ( v5 == &luaO_nilobject_ || v6 == &luaO_nilobject_ )
    return 0;
  else
    return luaV_equalobj(0, v5, v6);
}
