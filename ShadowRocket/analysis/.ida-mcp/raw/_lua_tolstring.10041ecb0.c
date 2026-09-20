// _lua_tolstring @ 0x10041ecb0
__int64 __fastcall lua_tolstring(__int64 a1, __int64 a2, _QWORD *a3)
{
  __int64 v6; // x0
  __int64 v7; // x20
  __int64 result; // x0
  __int64 v9; // x8
  __int64 v10; // x8

  v6 = sub_10041E7F8(a1, a2);
  if ( (*(_DWORD *)(v6 + 8) & 0xF) == 3 )
  {
    if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
      luaC_step(a1);
    v7 = sub_10041E7F8(a1, a2);
    luaO_tostring(a1, v7);
  }
  else
  {
    v7 = v6;
    if ( (*(_DWORD *)(v6 + 8) & 0xF) != 4 )
    {
      result = 0;
      if ( a3 )
        *a3 = 0;
      return result;
    }
  }
  if ( a3 )
  {
    v9 = *(_QWORD *)v7;
    if ( *(_BYTE *)(*(_QWORD *)v7 + 8LL) == 4 )
      v10 = *(unsigned __int8 *)(v9 + 11);
    else
      v10 = *(_QWORD *)(v9 + 16);
    *a3 = v10;
  }
  return *(_QWORD *)v7 + 24LL;
}
