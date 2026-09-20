// _lua_gc @ 0x10041fd40
__int64 __fastcall lua_gc(__int64 a1, int a2, int a3)
{
  __int64 v4; // x19
  __int64 result; // x0
  char v6; // w22
  __int64 v7; // x21
  int v8; // w8

  v4 = *(_QWORD *)(a1 + 24);
  result = 0xFFFFFFFFLL;
  if ( a2 > 3 )
  {
    if ( a2 > 5 )
    {
      switch ( a2 )
      {
        case 6:
          result = *(unsigned int *)(v4 + 204);
          *(_DWORD *)(v4 + 204) = a3;
          break;
        case 7:
          result = *(unsigned int *)(v4 + 208);
          if ( a3 <= 40 )
            v8 = 40;
          else
            v8 = a3;
          *(_DWORD *)(v4 + 208) = v8;
          break;
        case 9:
          return *(unsigned __int8 *)(v4 + 87);
      }
      return result;
    }
    if ( a2 == 4 )
      return (*(_DWORD *)(v4 + 24) + *(_DWORD *)(v4 + 16)) & 0x3FF;
    v6 = *(_BYTE *)(v4 + 87);
    *(_BYTE *)(v4 + 87) = 1;
    if ( a3 )
    {
      v7 = *(_QWORD *)(v4 + 24) + ((__int64)a3 << 10);
      luaE_setdebt(v4, v7);
      if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
        luaC_step(a1);
      *(_BYTE *)(v4 + 87) = v6;
      if ( v7 < 1 )
        return 0;
    }
    else
    {
      luaE_setdebt(v4, -2400);
      luaC_step(a1);
      *(_BYTE *)(v4 + 87) = v6;
    }
    return *(unsigned __int8 *)(v4 + 85) == 7;
  }
  if ( a2 > 1 )
  {
    if ( a2 != 2 )
      return (*(_QWORD *)(v4 + 24) + *(_QWORD *)(v4 + 16)) >> 10;
    luaC_fullgc(a1, 0);
    return 0;
  }
  if ( a2 )
  {
    if ( a2 == 1 )
    {
      luaE_setdebt(v4, 0);
      *(_BYTE *)(v4 + 87) = 1;
      return 0;
    }
  }
  else
  {
    *(_BYTE *)(v4 + 87) = 0;
    return 0;
  }
  return result;
}
