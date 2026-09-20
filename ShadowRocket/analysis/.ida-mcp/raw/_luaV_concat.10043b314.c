// _luaV_concat @ 0x10043b314
__int64 __fastcall luaV_concat(__int64 result, unsigned int a2)
{
  _QWORD *v2; // x19
  __int64 v3; // x24
  __int64 v4; // x23
  double *v5; // x20
  __int64 v6; // x21
  int v7; // w8
  int v8; // w8
  int v9; // w8
  __int64 v10; // x8
  __int64 v11; // x21
  __int64 v12; // x25
  double v13; // x8
  unsigned __int64 v14; // x8
  char *v15; // x20
  size_t v16; // x21
  __int64 v17; // x26
  __int64 v18; // x27
  __int64 v19; // x8
  size_t v20; // x22
  __int64 v21; // x22
  __int64 v22; // x0
  __int64 v23; // x1
  __int64 v24; // x2

  v2 = (_QWORD *)result;
  v3 = *(_QWORD *)(result + 16);
  while ( 1 )
  {
    v4 = a2;
    v5 = (double *)(v3 - 32);
    if ( (*(_DWORD *)(v3 - 24) & 0xFu) - 3 <= 1 )
    {
      v6 = v3 - 16;
      v7 = *(_DWORD *)(v3 - 8);
      if ( (v7 & 0xF) == 4 )
        goto LABEL_6;
      if ( (v7 & 0xF) == 3 )
        break;
    }
    result = luaT_trybinTM(v2, (__int64 *)(v3 - 32), (_DWORD *)(v3 - 16), (_OWORD *)(v3 - 32), 0x16u);
LABEL_11:
    v9 = 1;
LABEL_35:
    a2 = v4 - v9;
    v3 = v2[2] - 16LL * v9;
    v2[2] = v3;
    if ( (int)v4 - v9 <= 1 )
      return result;
  }
  result = luaO_tostring((int)v2, (double *)(v3 - 16));
  v7 = *(_DWORD *)(v3 - 8);
LABEL_6:
  if ( v7 == 68 )
  {
    v8 = *(_DWORD *)(v3 - 24);
    if ( !*(_BYTE *)(*(_QWORD *)(v3 - 16) + 11LL) )
    {
      if ( (*(_DWORD *)(v3 - 24) & 0xF) == 3 )
        result = luaO_tostring((int)v2, (double *)(v3 - 32));
      goto LABEL_11;
    }
  }
  else
  {
    v8 = *(_DWORD *)(v3 - 24);
  }
  if ( v8 == 68 && !*(_BYTE *)(*(_QWORD *)v5 + 11LL) )
  {
    *(_OWORD *)v5 = *(_OWORD *)v6;
    goto LABEL_11;
  }
  v10 = *(_QWORD *)v6;
  if ( *(_BYTE *)(*(_QWORD *)v6 + 8LL) == 4 )
    v11 = *(unsigned __int8 *)(v10 + 11);
  else
    v11 = *(_QWORD *)(v10 + 16);
  v12 = 1;
  if ( (int)v4 < 2 )
  {
LABEL_29:
    v15 = (char *)luaZ_openspace(v2, v2[3] + 176LL, v11);
    v16 = 0;
    v17 = (int)v12 + 1LL;
    v18 = v3 - 16LL * (int)v12;
    do
    {
      v19 = *(_QWORD *)v18;
      if ( *(_BYTE *)(*(_QWORD *)v18 + 8LL) == 4 )
        v20 = *(unsigned __int8 *)(v19 + 11);
      else
        v20 = *(_QWORD *)(v19 + 16);
      memcpy(&v15[v16], (const void *)(v19 + 24), v20);
      v16 += v20;
      --v17;
      v18 += 16;
    }
    while ( v17 > 1 );
    v21 = v3 - 16LL * (unsigned int)v12;
    result = luaS_newlstr((__int64)v2, v15, v16);
    *(_QWORD *)v21 = result;
    *(_DWORD *)(v21 + 8) = *(unsigned __int8 *)(result + 8) | 0x40;
    v9 = v12 - 1;
    goto LABEL_35;
  }
  while ( 1 )
  {
    if ( ((_DWORD)v5[1] & 0xF) != 4 )
    {
      if ( ((_DWORD)v5[1] & 0xF) != 3 )
        goto LABEL_29;
      luaO_tostring((int)v2, v5);
    }
    v13 = *v5;
    v14 = *(_BYTE *)(*(_QWORD *)v5 + 8LL) == 4
        ? *(unsigned __int8 *)(*(_QWORD *)&v13 + 11LL)
        : *(_QWORD *)(*(_QWORD *)&v13 + 16LL);
    if ( v14 >= (v11 ^ 0x7FFFFFFFFFFFFFFFuLL) )
      break;
    v5 -= 2;
    v11 += v14;
    if ( v4 == ++v12 )
    {
      LODWORD(v12) = v4;
      goto LABEL_29;
    }
  }
  v22 = luaG_runerror((__int64)v2, "string length overflow");
  return luaV_objlen(v22, v23, v24);
}
