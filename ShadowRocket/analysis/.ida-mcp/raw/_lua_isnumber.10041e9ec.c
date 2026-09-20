// _lua_isnumber @ 0x10041e9ec
__int64 __fastcall lua_isnumber(__int64 a1, __int64 a2)
{
  if ( *(_DWORD *)(sub_10041E7F8(a1, a2) + 8) == 3 )
    return 1;
  else
    return luaV_tonumber_();
}
