// _luaH_get @ 0x100438234
__int64 *__fastcall luaH_get(__int64 a1, __int64 *a2)
{
  unsigned int v4; // w8
  __int64 v5; // x20
  __int64 v6; // x10
  __int64 v7; // x8
  __int64 v9; // [xsp+8h] [xbp-28h] BYREF

  v4 = a2[1] & 0x3F;
  if ( v4 <= 3 )
  {
    if ( !v4 )
      return &luaO_nilobject_;
    if ( v4 == 3 && (unsigned int)luaV_tointeger(a2, &v9, 0) )
      return luaH_getint(a1, v9);
LABEL_13:
    v5 = sub_100437FF8(a1, a2);
    while ( !(unsigned int)luaV_equalobj(0, v5 + 16, a2) )
    {
      v7 = *(int *)(v5 + 28);
      v5 += 32 * v7;
      if ( !(_DWORD)v7 )
        return &luaO_nilobject_;
    }
    return (__int64 *)v5;
  }
  if ( v4 != 19 )
  {
    if ( v4 == 4 )
    {
      v5 = *(_QWORD *)(a1 + 24) + 32LL * (*(_DWORD *)(*a2 + 12) & (unsigned int)~(-1 << *(_BYTE *)(a1 + 11)));
      while ( *(_DWORD *)(v5 + 24) != 68 || *(_QWORD *)(v5 + 16) != *a2 )
      {
        v6 = *(int *)(v5 + 28);
        v5 += 32 * v6;
        if ( !(_DWORD)v6 )
          return &luaO_nilobject_;
      }
      return (__int64 *)v5;
    }
    goto LABEL_13;
  }
  return luaH_getint(a1, *a2);
}
