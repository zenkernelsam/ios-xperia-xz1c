// _luaG_ordererror @ 0x100426e7c
__int64 __fastcall luaG_ordererror(__int64 a1, __int64 a2, __int64 a3)
{
  const char *v3; // x8
  const char *v4; // x9
  __int64 v5; // x0
  __int64 v6; // x1
  __int64 v7; // x2
  __int64 v8; // x3

  v3 = luaT_typenames_[(*(_DWORD *)(a2 + 8) & 0xF) + 1];
  v4 = luaT_typenames_[(*(_DWORD *)(a3 + 8) & 0xF) + 1];
  if ( v3 == v4 )
    a1 = luaG_runerror(a1, "attempt to compare two %s values", luaT_typenames_[(*(_DWORD *)(a2 + 8) & 0xF) + 1]);
  v5 = luaG_runerror(a1, "attempt to compare %s with %s", v3, v4);
  return luaG_addinfo(v5, v6, v7, v8);
}
