// _luaV_equalobj @ 0x10043b0b4
__int64 __fastcall luaV_equalobj(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 *v3; // x19
  int v5; // w10
  int v6; // w8
  int v7; // w9
  __int64 result; // x0
  __int64 v12; // x8
  __int64 v13; // x0
  __int64 v14; // x8
  __int64 v15; // x0
  _DWORD *v16; // x8
  __int64 v17; // [xsp+0h] [xbp-30h] BYREF
  __int64 v18; // [xsp+8h] [xbp-28h] BYREF

  v3 = (__int64 *)a3;
  v5 = *(_DWORD *)(a2 + 8);
  v6 = v5 & 0x3F;
  v7 = *(_DWORD *)(a3 + 8);
  if ( v6 == (v7 & 0x3F) )
  {
    if ( (v5 & 0x3Fu) <= 4 )
    {
      if ( (v5 & 0x3Fu) > 1 )
      {
        if ( v6 != 3 )
          return *(_QWORD *)a2 == *(_QWORD *)a3;
        return *(double *)a2 == *(double *)a3;
      }
      if ( (v5 & 0x3F) != 0 )
        return *(_DWORD *)a2 == *(_DWORD *)a3;
      return 1;
    }
    if ( (v5 & 0x3Fu) > 0x12 )
    {
      if ( v6 == 20 )
        return luaS_eqlngstr(*(_QWORD *)a2, *(_QWORD *)a3);
      return *(_QWORD *)a2 == *(_QWORD *)a3;
    }
    if ( v6 != 5 )
    {
      if ( v6 != 7 )
        return *(_QWORD *)a2 == *(_QWORD *)a3;
      v12 = *(_QWORD *)a3;
      if ( *(_QWORD *)a2 == *(_QWORD *)a3 )
        return 1;
      if ( !a1 )
        return 0;
      v13 = *(_QWORD *)(*(_QWORD *)a2 + 16LL);
      if ( !v13 || (*(_BYTE *)(v13 + 10) & 0x20) != 0 )
        goto LABEL_31;
      result = (__int64)luaT_gettm(v13, 5, *(_QWORD *)(*(_QWORD *)(a1 + 24) + 288LL));
      if ( !result )
      {
        v12 = *v3;
LABEL_31:
        result = *(_QWORD *)(v12 + 16);
        if ( !result )
          return result;
        goto LABEL_40;
      }
LABEL_42:
      luaT_callTM((_QWORD *)a1, (_OWORD *)result, (_OWORD *)a2, v3, *(_OWORD **)(a1 + 16), 1);
      v16 = *(_DWORD **)(a1 + 16);
      result = (unsigned int)v16[2];
      if ( !(_DWORD)result )
        return result;
      if ( (_DWORD)result == 1 )
        return *v16 != 0;
      return 1;
    }
    v14 = *(_QWORD *)a3;
    if ( *(_QWORD *)a2 == *(_QWORD *)a3 )
      return 1;
    if ( !a1 )
      return 0;
    v15 = *(_QWORD *)(*(_QWORD *)a2 + 40LL);
    if ( v15 && (*(_BYTE *)(v15 + 10) & 0x20) == 0 )
    {
      result = (__int64)luaT_gettm(v15, 5, *(_QWORD *)(*(_QWORD *)(a1 + 24) + 288LL));
      if ( result )
        goto LABEL_42;
      v14 = *v3;
    }
    result = *(_QWORD *)(v14 + 40);
    if ( !result )
      return result;
LABEL_40:
    if ( (*(_BYTE *)(result + 10) & 0x20) == 0 )
    {
      result = (__int64)luaT_gettm(result, 5, *(_QWORD *)(*(_QWORD *)(a1 + 24) + 288LL));
      if ( !result )
        return result;
      goto LABEL_42;
    }
    return 0;
  }
  if ( (v5 & 0xF) != 3 || (v7 & 0xF) != 3 )
    return 0;
  if ( v5 == 19 )
  {
    v18 = *(_QWORD *)a2;
  }
  else
  {
    result = luaV_tointeger((double *)a2, &v18, 0);
    if ( !(_DWORD)result )
      return result;
    v7 = *((_DWORD *)v3 + 2);
  }
  if ( v7 == 19 )
    return v18 == *v3;
  result = luaV_tointeger((double *)v3, &v17, 0);
  v3 = &v17;
  if ( (_DWORD)result )
    return v18 == *v3;
  return result;
}
