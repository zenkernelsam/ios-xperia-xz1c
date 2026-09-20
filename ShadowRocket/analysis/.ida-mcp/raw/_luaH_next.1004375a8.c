// _luaH_next @ 0x1004375a8
__int64 __fastcall luaH_next(__int64 a1, __int64 a2, __int64 *a3)
{
  int v6; // w8
  __int64 v7; // x9
  unsigned int v8; // w8
  __int64 v9; // x22
  _QWORD *i; // x23
  __int64 v11; // x8
  int v12; // w10
  int v13; // w13
  __int64 v14; // x9
  unsigned int v15; // w11
  unsigned int v16; // w9
  int v17; // w8
  __int64 v18; // x11
  __int64 v20; // x8
  __int64 v21; // x0
  __int64 v22; // x1
  __int64 v23; // x2
  __int64 v24; // x3

  v6 = *((_DWORD *)a3 + 2);
  if ( v6 == 19 )
  {
    v7 = *a3;
    if ( (unsigned __int64)(*a3 - 2147483649LL) >= 0xFFFFFFFF80000000LL )
    {
      v8 = *(_DWORD *)(a2 + 12);
      if ( v8 >= (unsigned int)v7 )
        goto LABEL_14;
    }
LABEL_6:
    v9 = sub_100437FF8(a2, a3);
    for ( i = (_QWORD *)(v9 + 16); ; i = (_QWORD *)(v9 + 16) )
    {
      if ( (unsigned int)luaV_equalobj(0, i, a3) || *(_DWORD *)(v9 + 24) == 10 && (a3[1] & 0x40) != 0 && *i == *a3 )
      {
        v8 = *(_DWORD *)(a2 + 12);
        LODWORD(v7) = v8 + ((unsigned __int64)(v9 - *(_QWORD *)(a2 + 24)) >> 5) + 1;
        goto LABEL_14;
      }
      v11 = *(int *)(v9 + 28);
      if ( !(_DWORD)v11 )
        break;
      v9 += 32 * v11;
    }
    v21 = luaG_runerror(a1, "invalid key to 'next'");
    return luaH_resize(v21, v22, v23, v24);
  }
  if ( v6 )
    goto LABEL_6;
  LODWORD(v7) = 0;
  v8 = *(_DWORD *)(a2 + 12);
LABEL_14:
  v12 = v8 - v7;
  if ( v8 <= (unsigned int)v7 )
  {
LABEL_19:
    v16 = v7 - v8;
    v17 = 1 << *(_BYTE *)(a2 + 11);
    if ( (int)v16 >= v17 )
      return 0;
    while ( 1 )
    {
      v18 = *(_QWORD *)(a2 + 24) + 32LL * v16;
      if ( *(_DWORD *)(v18 + 8) )
        break;
      if ( v17 == ++v16 )
        return 0;
    }
    *(_OWORD *)a3 = *(_OWORD *)(v18 + 16);
    v20 = *(_QWORD *)(a2 + 24);
    v14 = 32LL * v16;
  }
  else
  {
    v13 = v7;
    v14 = 16LL * (unsigned int)v7;
    v15 = v13 + 1;
    while ( !*(_DWORD *)(*(_QWORD *)(a2 + 16) + 8LL + v14) )
    {
      v14 += 16;
      ++v15;
      if ( !--v12 )
      {
        LODWORD(v7) = v8;
        goto LABEL_19;
      }
    }
    *a3 = v15;
    *((_DWORD *)a3 + 2) = 19;
    v20 = *(_QWORD *)(a2 + 16);
  }
  *((_OWORD *)a3 + 1) = *(_OWORD *)(v20 + v14);
  return 1;
}
