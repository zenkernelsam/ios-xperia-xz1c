// _onig_st_insert @ 0x1003ef1d4
__int64 __fastcall onig_st_insert(__int64 a1, __int64 a2, __int64 a3)
{
  unsigned int v6; // w0
  unsigned int v7; // w22
  unsigned int v8; // w23
  __int64 v9; // x24
  __int64 v10; // x8
  __int64 *v11; // x24
  __int64 v12; // t1
  __int64 *v13; // x25
  int v14; // w0
  _QWORD *v15; // x0
  __int64 v17; // x9

  v6 = (*(__int64 (__fastcall **)(__int64))(*(_QWORD *)a1 + 8LL))(a2);
  v7 = v6;
  v8 = v6 % *(_DWORD *)(a1 + 8);
  v9 = *(_QWORD *)(*(_QWORD *)(a1 + 16) + 8LL * v8);
  if ( !v9 )
    goto LABEL_11;
  if ( *(_DWORD *)v9 == v6 && (*(_QWORD *)(v9 + 8) == a2 || !(**(unsigned int (__fastcall ***)(__int64))a1)(a2)) )
    goto LABEL_17;
  v12 = *(_QWORD *)(v9 + 24);
  v11 = (__int64 *)(v9 + 24);
  v10 = v12;
  if ( !v12 )
    goto LABEL_11;
  v13 = v11;
  v9 = v10;
  while ( 1 )
  {
    if ( *(_DWORD *)v9 == v7 )
    {
      if ( *(_QWORD *)(v9 + 8) == a2 )
        goto LABEL_17;
      v14 = (**(__int64 (__fastcall ***)(__int64))a1)(a2);
      v9 = *v13;
      if ( !v14 )
        break;
    }
    v13 = (__int64 *)(v9 + 24);
    v9 = *(_QWORD *)(v9 + 24);
    if ( !v9 )
      goto LABEL_11;
  }
  if ( v9 )
  {
LABEL_17:
    *(_QWORD *)(v9 + 16) = a3;
    return 1;
  }
  else
  {
LABEL_11:
    if ( *(_DWORD *)(a1 + 12) / *(_DWORD *)(a1 + 8) >= 6 )
    {
      sub_1003EF32C(a1);
      v8 = v7 % *(_DWORD *)(a1 + 8);
    }
    v15 = malloc(0x20u);
    if ( v15 )
    {
      *(_DWORD *)v15 = v7;
      v15[1] = a2;
      v15[2] = a3;
      v17 = *(_QWORD *)(a1 + 16);
      v15[3] = *(_QWORD *)(v17 + 8LL * v8);
      *(_QWORD *)(v17 + 8LL * v8) = v15;
      ++*(_DWORD *)(a1 + 12);
      return 0;
    }
    else
    {
      return 4294967291LL;
    }
  }
}
