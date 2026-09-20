// _onig_node_copy @ 0x1003e44c4
__int64 __fastcall onig_node_copy(_QWORD *a1, __int64 a2)
{
  char *v5; // x0
  void *v6; // x20
  __int128 v7; // q1
  __int128 v8; // q1
  void *v9; // x1
  __int64 v10; // x0
  __int64 v11; // x21

  *a1 = 0;
  if ( *(_DWORD *)a2 > 8u || ((1 << *(_DWORD *)a2) & 0x1C7) == 0 )
    return 4294967290LL;
  v5 = (char *)calloc(1u, 0x48u);
  if ( !v5 )
    return 4294967291LL;
  v6 = v5;
  v7 = *(_OWORD *)(a2 + 16);
  *(_OWORD *)v5 = *(_OWORD *)a2;
  *((_OWORD *)v5 + 1) = v7;
  v8 = *(_OWORD *)(a2 + 48);
  *((_OWORD *)v5 + 2) = *(_OWORD *)(a2 + 32);
  *((_OWORD *)v5 + 3) = v8;
  *((_QWORD *)v5 + 8) = *(_QWORD *)(a2 + 64);
  if ( *(_DWORD *)v5 == 1 )
  {
    if ( !*(_QWORD *)(a2 + 56) )
      goto LABEL_14;
    v10 = sub_1003E45B8(v5 + 56);
    if ( !(_DWORD)v10 )
      goto LABEL_14;
  }
  else if ( *(_DWORD *)v5
         || (v9 = *(void **)(a2 + 16),
             *((_DWORD *)v5 + 8) = 0,
             *((_QWORD *)v5 + 2) = v5 + 36,
             *((_QWORD *)v5 + 3) = v5 + 36,
             *((_DWORD *)v5 + 15) = 0,
             v10 = onig_node_str_cat((int)v5, v9),
             !(_DWORD)v10) )
  {
LABEL_14:
    v11 = 0;
    *a1 = v6;
    return v11;
  }
  v11 = v10;
  sub_1003E4348(v6);
  free(v6);
  return v11;
}
