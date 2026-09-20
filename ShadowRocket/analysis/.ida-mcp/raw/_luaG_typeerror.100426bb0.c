// _luaG_typeerror @ 0x100426bb0
__int64 __fastcall luaG_typeerror(__int64 a1, __int64 a2, const char *a3)
{
  const char *v5; // x21
  const char *v6; // x0
  __int64 v7; // x0
  const char *v8; // x1

  v5 = luaT_typenames_[(*(_DWORD *)(a2 + 8) & 0xF) + 1];
  v6 = (const char *)sub_100426C80();
  v7 = luaG_runerror(a1, "attempt to %s a %s value%s", a3, v5, v6);
  return luaG_runerror(v7, v8);
}
