// _onig_builtin_max @ 0x1003e26f8
__int64 __fastcall onig_builtin_max(__int64 a1)
{
  __int64 v2; // x8
  __int64 v3; // x1
  __int64 v4; // x9
  _OWORD *v5; // x9
  int v6; // t1
  __int64 v7; // x9
  unsigned __int64 v8; // x8
  _OWORD *v9; // x10
  __int64 v10; // x20
  __int64 v11; // x21
  __int64 v12; // x0
  __int64 v13; // x22
  __int64 v14; // x9
  __int64 v15; // x8
  _OWORD *v16; // x10
  int v17; // w9
  __int64 v18; // x8
  __int64 v19; // x0
  int v20; // w8
  __int64 result; // x0
  __int64 v22; // x8
  __int64 v23; // x9
  __int64 v24; // x8

  v2 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
  v3 = *(int *)(a1 + 8);
  v4 = *(_QWORD *)(v2 + 56) + (v3 << 7);
  v6 = *(_DWORD *)(v4 - 128);
  v5 = (_OWORD *)(v4 - 128);
  if ( v6 != *(_DWORD *)(v2 + 48) )
  {
    v5[6] = 0u;
    v5[7] = 0u;
    v5[4] = 0u;
    v5[5] = 0u;
    v5[2] = 0u;
    v5[3] = 0u;
    *v5 = 0u;
    v5[1] = 0u;
    *(_DWORD *)v5 = *(_DWORD *)(v2 + 48);
    v3 = *(unsigned int *)(a1 + 8);
  }
  if ( (int)v3 < 1 )
    return 4294967266LL;
  v7 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
  v8 = *(_QWORD *)(v7 + 56) + ((unsigned __int64)(unsigned int)v3 << 7);
  v9 = (_OWORD *)(v8 - 128);
  if ( *(_DWORD *)(v8 - 128) != *(_DWORD *)(v7 + 48) )
  {
    *(_OWORD *)(v8 - 32) = 0u;
    *(_OWORD *)(v8 - 16) = 0u;
    *(_OWORD *)(v8 - 64) = 0u;
    *(_OWORD *)(v8 - 48) = 0u;
    *(_OWORD *)(v8 - 96) = 0u;
    *(_OWORD *)(v8 - 80) = 0u;
    *v9 = 0u;
    *(_OWORD *)(v8 - 112) = 0u;
    *(_DWORD *)v9 = *(_DWORD *)(v7 + 48);
    v3 = *(unsigned int *)(a1 + 8);
  }
  v10 = *(_QWORD *)(v8 - 104);
  v11 = *(_DWORD *)(v8 - 120) ? *(_QWORD *)(v8 - 112) : 0LL;
  v12 = onig_reg_callout_list_at(*(_QWORD *)(a1 + 16), v3);
  if ( !v12 || *(_DWORD *)(v12 + 4) != 1 )
    return 4294967266LL;
  v13 = *(_QWORD *)(v12 + 80);
  if ( *(_DWORD *)(v12 + 64) == 16 )
  {
    if ( (int)v13 < 1 )
      return 4294967266LL;
    v14 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
    v15 = *(_QWORD *)(v14 + 56) + ((*(_QWORD *)(v12 + 80) & 0x7FFFFFFFLL) << 7);
    v16 = (_OWORD *)(v15 - 128);
    if ( *(_DWORD *)(v15 - 128) != *(_DWORD *)(v14 + 48) )
    {
      *(_OWORD *)(v15 - 32) = 0u;
      *(_OWORD *)(v15 - 16) = 0u;
      *(_OWORD *)(v15 - 64) = 0u;
      *(_OWORD *)(v15 - 48) = 0u;
      *(_OWORD *)(v15 - 96) = 0u;
      *(_OWORD *)(v15 - 80) = 0u;
      *v16 = 0u;
      *(_OWORD *)(v15 - 112) = 0u;
      *(_DWORD *)v16 = *(_DWORD *)(v14 + 48);
    }
    v17 = *(_DWORD *)(v15 - 120);
    v18 = *(_QWORD *)(v15 - 112);
    if ( v17 )
      v13 = v18;
    else
      v13 = 0;
  }
  v19 = onig_reg_callout_list_at(*(_QWORD *)(a1 + 16), *(unsigned int *)(a1 + 8));
  if ( !v19 || *(_DWORD *)(v19 + 4) != 1 )
    return 4294967266LL;
  v20 = *(_DWORD *)(v19 + 96);
  result = 4294967064LL;
  if ( (unsigned int)(v20 - 60) <= 0x1C && ((1 << (v20 - 60)) & 0x10000005) != 0 )
  {
    if ( *(_DWORD *)a1 == 2 )
    {
      if ( v20 == 88 )
      {
        --v11;
        goto LABEL_31;
      }
      if ( v20 != 60 )
      {
LABEL_31:
        v22 = *(unsigned int *)(a1 + 8);
        if ( (int)v22 >= 1 )
        {
          v23 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
          v24 = *(_QWORD *)(v23 + 56) + (v22 << 7);
          *(_DWORD *)(v24 - 120) = 1;
          *(_QWORD *)(v24 - 112) = v11;
          *(_QWORD *)(v24 - 104) = v10;
          *(_DWORD *)(v24 - 128) = *(_DWORD *)(v23 + 48);
          return 0;
        }
        return 4294967266LL;
      }
    }
    else if ( v20 == 60 )
    {
      goto LABEL_31;
    }
    if ( v11 >= v13 )
      return 1;
    ++v11;
    goto LABEL_31;
  }
  return result;
}
