// _luaD_precall @ 0x1004279dc
__int64 __fastcall luaD_precall(__int64 a1, char *a2, __int16 a3)
{
  __int64 v6; // x8
  char *v7; // x22
  int v8; // w9
  __int64 v9; // x0
  char *v10; // x8
  __int64 v11; // x23
  __int64 v12; // x8
  unsigned __int64 v13; // x24
  unsigned int v14; // w25
  __int64 v15; // x1
  __int64 v16; // x21
  __int64 v17; // x9
  int v18; // w8
  char *v19; // x24
  __int64 v20; // x1
  char *v21; // x8
  _OWORD *v22; // x9
  char *v23; // x22
  __int64 (__fastcall *v24)(__int64); // x21
  __int64 v25; // x0
  __int64 v26; // x9
  __int64 v27; // x0
  __int64 v29; // x21
  char *v30; // x8
  __int64 v31; // x8
  int v32; // w1
  __int64 v33; // x0
  __int64 v34; // x1
  __int64 v35; // x2

  while ( 1 )
  {
    v6 = *(_QWORD *)(a1 + 56);
    v7 = &a2[-v6];
    v8 = *((_DWORD *)a2 + 2) & 0x3F;
    if ( v8 == 6 )
      break;
    if ( v8 == 22 )
      goto LABEL_27;
    if ( v8 == 38 )
    {
      a2 = (char *)(*(_QWORD *)a2 + 24LL);
LABEL_27:
      v24 = *(__int64 (__fastcall **)(__int64))a2;
      if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
        luaC_step(a1);
      if ( (__int64)(*(_QWORD *)(a1 + 48) - *(_QWORD *)(a1 + 16)) <= 335 )
        luaD_growstack(a1, 20);
      v25 = *(_QWORD *)(*(_QWORD *)(a1 + 32) + 24LL);
      if ( !v25 )
        v25 = luaE_extendCI(a1);
      *(_QWORD *)(a1 + 32) = v25;
      *(_WORD *)(v25 + 64) = a3;
      v26 = *(_QWORD *)(a1 + 16) + 320LL;
      *(_QWORD *)v25 = &v7[*(_QWORD *)(a1 + 56)];
      *(_QWORD *)(v25 + 8) = v26;
      *(_BYTE *)(v25 + 66) = 0;
      if ( (*(_BYTE *)(a1 + 200) & 1) != 0 )
        luaD_hook(a1, 0, -1);
      v27 = v24(a1);
      luaD_poscall(a1, *(_QWORD *)(a1 + 16) - 16LL * (int)v27, v27);
      return 1;
    }
    if ( (__int64)(*(_QWORD *)(a1 + 48) - *(_QWORD *)(a1 + 16)) <= 16 )
    {
      luaD_growstack(a1, 1);
      v6 = *(_QWORD *)(a1 + 56);
    }
    a2 = &v7[v6];
    v9 = luaT_gettmbyobj(a1, &v7[v6], 23);
    if ( (*(_DWORD *)(v9 + 8) & 0xF) != 6 )
    {
      v33 = luaG_typeerror(a1, (__int64)a2, "call");
      return luaD_poscall(v33, v34, v35);
    }
    v10 = *(char **)(a1 + 16);
    if ( v10 > a2 )
    {
      do
      {
        *(_OWORD *)v10 = *((_OWORD *)v10 - 1);
        v10 -= 16;
      }
      while ( v10 > a2 );
      v10 = *(char **)(a1 + 16);
    }
    *(_QWORD *)(a1 + 16) = v10 + 16;
    *(_OWORD *)a2 = *(_OWORD *)v9;
  }
  v11 = *(_QWORD *)(*(_QWORD *)a2 + 24LL);
  v12 = *(_QWORD *)(a1 + 16);
  v13 = (unsigned __int64)(v12 - (_QWORD)a2) >> 4;
  if ( *(__int64 *)(*(_QWORD *)(a1 + 24) + 24LL) >= 1 )
  {
    luaC_step(a1);
    v12 = *(_QWORD *)(a1 + 16);
  }
  v14 = v13 - 1;
  v15 = *(unsigned __int8 *)(v11 + 12);
  if ( v15 >= (*(_QWORD *)(a1 + 48) - v12) >> 4 )
    luaD_growstack(a1, v15);
  v16 = *(unsigned __int8 *)(v11 + 10);
  if ( (int)v13 <= (int)v16 )
  {
    v17 = *(_QWORD *)(a1 + 16);
    v18 = v16 - v13 + 1;
    do
    {
      *(_DWORD *)(v17 + 8) = 0;
      v17 += 16;
      --v18;
    }
    while ( v18 );
    *(_QWORD *)(a1 + 16) = v17;
    v14 = v16;
  }
  if ( *(_BYTE *)(v11 + 11) )
  {
    v19 = *(char **)(a1 + 16);
    v20 = *(unsigned __int8 *)(v11 + 12);
    if ( v20 >= (__int64)(*(_QWORD *)(a1 + 48) - (_QWORD)v19) >> 4 )
    {
      luaD_growstack(a1, v20);
      v19 = *(char **)(a1 + 16);
    }
    if ( (_DWORD)v16 )
    {
      v21 = &v19[-16 * v14 + 8];
      do
      {
        v22 = *(_OWORD **)(a1 + 16);
        *(_QWORD *)(a1 + 16) = v22 + 1;
        *v22 = *(_OWORD *)(v21 - 8);
        *(_DWORD *)v21 = 0;
        v21 += 16;
        --v16;
      }
      while ( v16 );
    }
    v23 = &v7[*(_QWORD *)(a1 + 56)];
  }
  else
  {
    v23 = &v7[*(_QWORD *)(a1 + 56)];
    v19 = v23 + 16;
  }
  v29 = *(_QWORD *)(*(_QWORD *)(a1 + 32) + 24LL);
  if ( !v29 )
    v29 = luaE_extendCI(a1);
  *(_QWORD *)(a1 + 32) = v29;
  *(_WORD *)(v29 + 64) = a3;
  *(_QWORD *)(v29 + 32) = v19;
  v30 = &v19[16 * *(unsigned __int8 *)(v11 + 12)];
  *(_QWORD *)v29 = v23;
  *(_QWORD *)(v29 + 8) = v30;
  *(_QWORD *)(v29 + 40) = *(_QWORD *)(v11 + 56);
  *(_BYTE *)(v29 + 66) = 2;
  *(_QWORD *)(a1 + 16) = v30;
  if ( (*(_BYTE *)(a1 + 200) & 1) == 0 )
    return 0;
  *(_QWORD *)(v29 + 40) += 4LL;
  v31 = *(_QWORD *)(v29 + 16);
  if ( (*(_BYTE *)(v31 + 66) & 2) != 0 && (*(_DWORD *)(*(_QWORD *)(v31 + 40) - 4LL) & 0x3F) == 0x25 )
  {
    *(_BYTE *)(v29 + 66) = 34;
    v32 = 4;
  }
  else
  {
    v32 = 0;
  }
  luaD_hook(a1, v32, -1);
  *(_QWORD *)(v29 + 40) -= 4LL;
  return 0;
}
