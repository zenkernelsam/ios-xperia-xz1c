// _lua_getfield @ 0x10041f2bc
__int64 __fastcall lua_getfield(__int64 a1, __int64 a2, char *a3)
{
  __int64 v5; // x21
  __int64 v6; // x22
  __int64 v7; // x0
  __int64 v8; // x2

  v5 = sub_10041E7F8(a1, a2);
  v6 = *(_QWORD *)(a1 + 16);
  v7 = luaS_new(a1, a3);
  *(_QWORD *)v6 = v7;
  *(_DWORD *)(v6 + 8) = *(unsigned __int8 *)(v7 + 8) | 0x40;
  v8 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)(a1 + 16) = v8 + 16;
  luaV_gettable(a1, v5, v8, v8);
  return *(_DWORD *)(*(_QWORD *)(a1 + 16) - 8LL) & 0xF;
}
