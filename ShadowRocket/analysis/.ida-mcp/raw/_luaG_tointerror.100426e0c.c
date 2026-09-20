// _luaG_tointerror @ 0x100426e0c
__int64 __fastcall luaG_tointerror(__int64 a1, __int64 *a2)
{
  const char *v3; // x0
  __int64 v4; // x0
  __int64 v6; // [xsp+8h] [xbp-28h] BYREF

  if ( *((_DWORD *)a2 + 2) == 19 )
    v6 = *a2;
  else
    luaV_tointeger(a2, &v6, 0);
  v3 = (const char *)sub_100426C80(a1);
  v4 = luaG_runerror(a1, "number%s has no integer representation", v3);
  return luaG_ordererror(v4);
}
