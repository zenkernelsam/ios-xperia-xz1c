// _lua_createtable @ 0x10041f490
__int64 __fastcall lua_createtable(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  __int64 v7; // x8

  if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
    luaC_step(a1);
  result = luaH_new(a1);
  v7 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v7 = result;
  *(_DWORD *)(v7 + 8) = 69;
  *(_QWORD *)(a1 + 16) += 16LL;
  if ( (int)a2 > 0 || (int)a3 >= 1 )
    return luaH_resize(a1, result, a2, a3);
  return result;
}
