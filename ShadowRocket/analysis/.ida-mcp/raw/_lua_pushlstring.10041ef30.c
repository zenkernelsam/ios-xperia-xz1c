// _lua_pushlstring @ 0x10041ef30
__int64 __fastcall lua_pushlstring(__int64 a1, void *a2, size_t a3)
{
  __int64 v6; // x0
  __int64 v7; // x8

  if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
    luaC_step(a1);
  v6 = luaS_newlstr(a1, a2, a3);
  v7 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v7 = v6;
  *(_DWORD *)(v7 + 8) = *(unsigned __int8 *)(v6 + 8) | 0x40;
  *(_QWORD *)(a1 + 16) += 16LL;
  return v6 + 24;
}
