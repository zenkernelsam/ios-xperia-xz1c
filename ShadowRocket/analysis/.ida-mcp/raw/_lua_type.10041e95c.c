// _lua_type @ 0x10041e95c
__int64 __fastcall lua_type(__int64 a1, __int64 a2)
{
  __int64 v2; // x0

  v2 = sub_10041E7F8(a1, a2);
  if ( (__int64 *)v2 == &luaO_nilobject_ )
    return 0xFFFFFFFFLL;
  else
    return *(_DWORD *)(v2 + 8) & 0xF;
}
