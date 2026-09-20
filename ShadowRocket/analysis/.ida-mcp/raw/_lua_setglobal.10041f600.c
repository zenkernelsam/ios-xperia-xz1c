// _lua_setglobal @ 0x10041f600
__int64 __fastcall lua_setglobal(__int64 a1, char *a2)
{
  __int64 v4; // x21
  __int64 v5; // x22
  __int64 v6; // x0
  __int64 v7; // x2
  __int64 result; // x0

  v4 = luaH_getint(*(_QWORD *)(*(_QWORD *)(a1 + 24) + 64LL), 2);
  v5 = *(_QWORD *)(a1 + 16);
  v6 = luaS_new(a1, a2);
  *(_QWORD *)v5 = v6;
  *(_DWORD *)(v5 + 8) = *(unsigned __int8 *)(v6 + 8) | 0x40;
  v7 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)(a1 + 16) = v7 + 16;
  result = luaV_settable(a1, v4, v7, v7 - 16);
  *(_QWORD *)(a1 + 16) -= 32LL;
  return result;
}
