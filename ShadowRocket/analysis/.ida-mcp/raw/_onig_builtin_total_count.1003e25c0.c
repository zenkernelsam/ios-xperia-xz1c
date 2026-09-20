// _onig_builtin_total_count @ 0x1003e25c0
__int64 __fastcall onig_builtin_total_count(int *a1)
{
  __int64 v2; // x0
  int v3; // w9
  __int64 v5; // x8
  __int64 v6; // x10
  __int64 v7; // x11
  __int64 v8; // x12
  int v9; // w13
  __int64 v10; // x14
  __int64 v11; // x16
  __int64 v12; // x9
  bool v13; // zf
  __int64 v14; // x13
  unsigned int v15; // w9
  __int64 v16; // x10
  __int64 result; // x0
  __int64 v18; // x11
  __int64 v19; // x10
  __int64 v20; // x9
  __int64 v21; // x12

  v2 = onig_reg_callout_list_at(*((_QWORD *)a1 + 2), (unsigned int)a1[2]);
  if ( !v2 || *(_DWORD *)(v2 + 4) != 1 )
    return 4294967266LL;
  v3 = *(_DWORD *)(v2 + 80);
  if ( (unsigned int)(v3 - 60) > 0x1C || ((1 << (v3 - 60)) & 0x10000005) == 0 )
    return 4294967064LL;
  v5 = (unsigned int)a1[2];
  if ( (int)v5 < 1 )
    return 4294967266LL;
  v6 = *(_QWORD *)(*((_QWORD *)a1 + 9) + 72LL);
  v7 = *(_QWORD *)(v6 + 56) + (v5 << 7);
  v8 = *(_QWORD *)(v7 - 112);
  if ( !*(_DWORD *)(v7 - 120) )
    v8 = 0;
  v9 = *a1;
  if ( v3 == 60 )
    v10 = v8;
  else
    v10 = v8 + 1;
  v11 = v8 - 1;
  if ( v3 == 60 )
    ++v8;
  v12 = v3 == 88 ? v11 : v8;
  v13 = v9 == 2;
  v14 = v9 == 2 ? v12 : v10;
  v15 = v13 ? 2 : 1;
  *(_DWORD *)(v7 - 120) = 1;
  *(_QWORD *)(v7 - 112) = v14;
  *(_DWORD *)(v7 - 128) = *(_DWORD *)(v6 + 48);
  v16 = (unsigned int)a1[2];
  if ( (int)v16 < 1 )
    return 4294967266LL;
  result = 0;
  v18 = *(_QWORD *)(*((_QWORD *)a1 + 9) + 72LL);
  v19 = *(_QWORD *)(v18 + 56) + (v16 << 7);
  v20 = v19 + 24LL * v15;
  if ( *(_DWORD *)(v20 - 120) )
    v21 = *(_QWORD *)(v20 - 112) + 1LL;
  else
    v21 = 1;
  *(_DWORD *)(v20 - 120) = 1;
  *(_QWORD *)(v20 - 112) = v21;
  *(_DWORD *)(v19 - 128) = *(_DWORD *)(v18 + 48);
  return result;
}
