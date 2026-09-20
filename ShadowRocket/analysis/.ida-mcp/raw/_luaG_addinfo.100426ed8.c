// _luaG_addinfo @ 0x100426ed8
__int64 __fastcall luaG_addinfo(__int64 a1, const char *a2, __int64 a3, int a4)
{
  char v8[60]; // [xsp+1Ch] [xbp-64h] BYREF

  if ( a3 )
    luaO_chunkid((int)v8, (char *)(a3 + 24));
  else
    *(_WORD *)v8 = 63;
  return luaO_pushfstring(a1, "%s:%d: %s", v8, a4, a2);
}
