// _onig_st_lookup @ 0x1003ef0dc
__int64 __fastcall onig_st_lookup(__int64 a1, __int64 a2, _QWORD *a3)
{
  unsigned int v6; // w0
  __int64 v7; // x23
  unsigned int v8; // w22
  __int64 v9; // x8
  __int64 *v10; // x23
  __int64 v11; // t1
  __int64 *v12; // x24
  int v13; // w0

  v6 = (*(__int64 (__fastcall **)(__int64))(*(_QWORD *)a1 + 8LL))(a2);
  v7 = *(_QWORD *)(*(_QWORD *)(a1 + 16) + 8LL * (v6 % *(_DWORD *)(a1 + 8)));
  if ( !v7 )
    return 0;
  v8 = v6;
  if ( *(_DWORD *)v7 != v6 || *(_QWORD *)(v7 + 8) != a2 && (**(unsigned int (__fastcall ***)(__int64))a1)(a2) )
  {
    v11 = *(_QWORD *)(v7 + 24);
    v10 = (__int64 *)(v7 + 24);
    v9 = v11;
    if ( !v11 )
      return 0;
    v12 = v10;
    v7 = v9;
    while ( 1 )
    {
      if ( *(_DWORD *)v7 == v8 )
      {
        if ( *(_QWORD *)(v7 + 8) == a2 )
          goto LABEL_13;
        v13 = (**(__int64 (__fastcall ***)(__int64))a1)(a2);
        v7 = *v12;
        if ( !v13 )
          break;
      }
      v12 = (__int64 *)(v7 + 24);
      v7 = *(_QWORD *)(v7 + 24);
      if ( !v7 )
        return 0;
    }
    if ( !v7 )
      return 0;
  }
LABEL_13:
  if ( a3 )
    *a3 = *(_QWORD *)(v7 + 16);
  return 1;
}
