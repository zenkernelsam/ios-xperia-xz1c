// _luaV_finishOp @ 0x10043b714
__int64 __fastcall luaV_finishOp(__int64 result)
{
  __int64 v1; // x19
  __int64 v2; // x20
  __int64 v3; // x8
  unsigned __int64 v4; // x21
  unsigned int v5; // w9
  _OWORD *v6; // x11
  __int64 v7; // x8
  _DWORD *v8; // x9
  int v9; // w8
  int v10; // w8
  __int64 v11; // x10
  unsigned __int64 v12; // x1
  int v13; // w9

  v1 = result;
  v2 = *(_QWORD *)(result + 32);
  v3 = *(_QWORD *)(v2 + 32);
  v4 = *(unsigned int *)(*(_QWORD *)(v2 + 40) - 4LL);
  v5 = *(_DWORD *)(*(_QWORD *)(v2 + 40) - 4LL) & 0x3F;
  if ( v5 <= 0x1B )
  {
    if ( v5 - 12 >= 0xF && v5 - 6 >= 2 )
      return result;
LABEL_3:
    v6 = (_OWORD *)(*(_QWORD *)(result + 16) - 16LL);
    *(_QWORD *)(result + 16) = v6;
    *(_OWORD *)(v3 + 16LL * (unsigned __int8)(v4 >> 6)) = *v6;
    return result;
  }
  if ( (*(_DWORD *)(*(_QWORD *)(v2 + 40) - 4LL) & 0x3Fu) <= 0x1E )
  {
    if ( v5 == 28 )
      goto LABEL_3;
    if ( v5 != 29 )
      return result;
    v11 = *(_QWORD *)(result + 16);
    v12 = (v11 - 32 - v3 - ((v4 >> 19) & 0x1FF0)) >> 4;
    *(_OWORD *)(v11 - 48) = *(_OWORD *)(v11 - 16);
    if ( (int)v12 >= 2 )
    {
      *(_QWORD *)(result + 16) = v11 - 32;
      result = luaV_concat(result, v12);
    }
    *(_OWORD *)(*(_QWORD *)(v2 + 32) + 16LL * (unsigned __int8)(v4 >> 6)) = *(_OWORD *)(*(_QWORD *)(v1 + 16) - 16LL);
LABEL_28:
    *(_QWORD *)(v1 + 16) = *(_QWORD *)(v2 + 8);
    return result;
  }
  if ( v5 - 31 >= 3 )
  {
    if ( v5 == 36 )
    {
      if ( (v4 & 0x7FC000) == 0 )
        return result;
    }
    else if ( v5 != 41 )
    {
      return result;
    }
    goto LABEL_28;
  }
  v7 = *(_QWORD *)(result + 16);
  v8 = (_DWORD *)(v7 - 16);
  v9 = *(_DWORD *)(v7 - 8);
  if ( v9 )
    v10 = v9 == 1 && *v8 == 0;
  else
    v10 = 1;
  *(_QWORD *)(result + 16) = v8;
  v13 = *(char *)(v2 + 66);
  if ( v13 < 0 )
    *(_BYTE *)(v2 + 66) = v13 & 0x7F;
  else
    v10 ^= 1u;
  if ( v10 != (unsigned __int8)((unsigned int)v4 >> 6) )
    *(_QWORD *)(v2 + 40) += 4LL;
  return result;
}
