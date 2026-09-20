// _lua_pushstring @ 0x10041efa8
__int64 __fastcall lua_pushstring(__int64 a1, char *a2)
{
  __int64 v4; // x0
  __int64 v5; // x8
  __int64 result; // x0
  __int64 v7; // x8

  if ( a2 )
  {
    if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
      luaC_step(a1);
    v4 = luaS_new(a1, a2);
    v5 = *(_QWORD *)(a1 + 16);
    *(_QWORD *)v5 = v4;
    *(_DWORD *)(v5 + 8) = *(unsigned __int8 *)(v4 + 8) | 0x40;
    result = v4 + 24;
    v7 = *(_QWORD *)(a1 + 16);
  }
  else
  {
    result = 0;
    v7 = *(_QWORD *)(a1 + 16);
    *(_DWORD *)(v7 + 8) = 0;
  }
  *(_QWORD *)(a1 + 16) = v7 + 16;
  return result;
}
