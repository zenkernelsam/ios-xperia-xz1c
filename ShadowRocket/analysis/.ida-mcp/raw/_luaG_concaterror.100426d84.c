// _luaG_concaterror @ 0x100426d84
__int64 __fastcall luaG_concaterror(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x0

  if ( (*(_DWORD *)(a2 + 8) & 0xFu) - 3 < 2 )
    a2 = a3;
  v3 = luaG_typeerror(a1, a2, "concatenate");
  return luaG_opinterror(v3);
}
