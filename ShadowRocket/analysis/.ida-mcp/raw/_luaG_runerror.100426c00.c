// _luaG_runerror @ 0x100426c00
__int64 luaG_runerror(__int64 a1, char *a2, ...)
{
  __int64 v3; // x20
  __int64 v4; // x0
  _QWORD *v5; // x9
  __int64 v6; // x8
  __int64 v7; // x3
  __int64 v8; // x0

  v3 = *(_QWORD *)(a1 + 32);
  v4 = luaO_pushvfstring(a1, a2);
  if ( (*(_BYTE *)(v3 + 66) & 2) != 0 )
  {
    v5 = *(_QWORD **)(**(_QWORD **)v3 + 24LL);
    v6 = v5[9];
    if ( v6 )
      v7 = *(unsigned int *)(v6 + 4 * ((((*(_QWORD *)(v3 + 40) - v5[7]) << 30) - 0x100000000LL) >> 32));
    else
      v7 = 0xFFFFFFFFLL;
    luaG_addinfo(a1, v4, v5[13], v7);
  }
  v8 = luaG_errormsg(a1);
  return sub_100426C80(v8);
}
