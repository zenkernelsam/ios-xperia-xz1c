// _onig_reduce_nested_quantifier @ 0x1003e4a04
__int64 __fastcall onig_reduce_nested_quantifier(__int64 a1)
{
  _OWORD *v2; // x19
  int v3; // w21
  int v4; // w0
  int v5; // w8
  __int64 result; // x0
  int v7; // w8
  unsigned __int64 v8; // d0
  int v9; // w0
  int v10; // w1
  int v11; // w0
  __int128 v12; // q0
  __int128 v13; // q1
  __int128 v14; // q2
  const mach_header_64 *v15; // d0

  v2 = *(_OWORD **)(a1 + 16);
  v3 = ((__int64 (*)(void))sub_1003E4B90)();
  v4 = sub_1003E4B90(v2);
  if ( v3 < 0 || (v5 = v4, v4 < 0) )
  {
    v9 = *(_DWORD *)(a1 + 24);
    if ( v9 != *(_DWORD *)(a1 + 28) )
      return 0;
    v10 = *((_DWORD *)v2 + 6);
    if ( v10 != *((_DWORD *)v2 + 7) )
      return 0;
    v11 = onig_positive_int_multiply(v9, v10);
    if ( v11 < 0 )
      return 4294967095LL;
    *(_DWORD *)(a1 + 24) = v11;
    *(_DWORD *)(a1 + 28) = v11;
    *(_QWORD *)(a1 + 16) = *((_QWORD *)v2 + 2);
LABEL_22:
    *((_QWORD *)v2 + 2) = 0;
    sub_1003E4348(v2);
    free(v2);
    return 0;
  }
  result = 0;
  v7 = dword_1006128AC[6 * v5 + v3];
  if ( v7 <= 3 )
  {
    if ( v7 == 1 )
    {
      *(_OWORD *)a1 = *v2;
      v12 = v2[1];
      v13 = v2[2];
      v14 = v2[3];
      *(_QWORD *)(a1 + 64) = *((_QWORD *)v2 + 8);
      *(_OWORD *)(a1 + 32) = v13;
      *(_OWORD *)(a1 + 48) = v14;
      *(_OWORD *)(a1 + 16) = v12;
    }
    else
    {
      if ( v7 == 2 )
      {
        *(_QWORD *)(a1 + 16) = *((_QWORD *)v2 + 2);
        v8 = 0xFFFFFFFF00000000LL;
      }
      else
      {
        if ( v7 != 3 )
          return result;
        *(_QWORD *)(a1 + 16) = *((_QWORD *)v2 + 2);
        v8 = 0xFFFFFFFF00000001LL;
      }
      *(_QWORD *)(a1 + 24) = v8;
      *(_DWORD *)(a1 + 32) = 1;
    }
    goto LABEL_22;
  }
  switch ( v7 )
  {
    case 4:
      *(_QWORD *)(a1 + 16) = *((_QWORD *)v2 + 2);
      v15 = (const mach_header_64 *)0xFFFFFFFF00000000LL;
LABEL_21:
      *(_QWORD *)(a1 + 24) = v15;
      *(_DWORD *)(a1 + 32) = 0;
      goto LABEL_22;
    case 5:
      *(_QWORD *)(a1 + 16) = *((_QWORD *)v2 + 2);
      v15 = &_mh_execute_header;
      goto LABEL_21;
    case 6:
      *(_QWORD *)(a1 + 24) = &_mh_execute_header;
      *(_DWORD *)(a1 + 32) = 0;
      *((_QWORD *)v2 + 3) = 0xFFFFFFFF00000001LL;
      *((_DWORD *)v2 + 8) = 1;
      return 0;
  }
  return result;
}
