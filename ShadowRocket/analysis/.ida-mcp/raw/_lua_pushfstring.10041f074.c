// _lua_pushfstring @ 0x10041f074
__int64 __fastcall lua_pushfstring(__int64 a1, char *a2)
{
  int v3; // w20

  v3 = a1;
  if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
    luaC_step(a1);
  return luaO_pushvfstring(v3, a2);
}
