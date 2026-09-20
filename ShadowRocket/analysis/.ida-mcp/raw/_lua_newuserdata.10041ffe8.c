// _lua_newuserdata @ 0x10041ffe8
__int64 __fastcall lua_newuserdata(__int64 a1, __int64 a2)
{
  __int64 v4; // x0
  __int64 v5; // x8

  if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
    luaC_step(a1);
  v4 = luaS_newudata(a1, a2);
  v5 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v5 = v4;
  *(_DWORD *)(v5 + 8) = 71;
  *(_QWORD *)(a1 + 16) += 16LL;
  return v4 + 40;
}
