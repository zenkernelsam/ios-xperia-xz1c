// _ikcp_parse_data @ 0x1003f6f44
void __fastcall ikcp_parse_data(__int64 a1, _DWORD *a2)
{
  int v2; // w8
  int v3; // w9
  __int64 *v5; // x20
  __int64 **v6; // x10
  __int64 *v7; // x9
  int v8; // w10
  int v9; // w11
  __int64 v10; // x8
  __int64 *v11; // x9
  int v12; // w10
  unsigned int v13; // w11
  _QWORD *v14; // x12
  __int64 v15; // x13
  __int64 **v16; // x12

  v2 = a2[9];
  v3 = *(_DWORD *)(a1 + 24);
  if ( v2 - v3 >= 0 && v2 - (v3 + *(_DWORD *)(a1 + 60)) < 0 )
  {
    v5 = (__int64 *)(a1 + 184);
    v6 = (__int64 **)(a1 + 192);
    while ( 1 )
    {
      v7 = *v6;
      if ( *v6 == v5 )
      {
LABEL_7:
        *(_QWORD *)a2 = a2;
        *((_QWORD *)a2 + 1) = v7;
        v10 = *v7;
        *(_QWORD *)a2 = *v7;
        *(_QWORD *)(v10 + 8) = a2;
        *v7 = (__int64)a2;
        ++*(_DWORD *)(a1 + 92);
        goto LABEL_14;
      }
      v8 = *((_DWORD *)v7 + 9);
      v9 = v2 - v8;
      if ( v2 == v8 )
        break;
      v6 = (__int64 **)(v7 + 1);
      if ( v9 >= 1 )
        goto LABEL_7;
    }
    if ( off_1008032B0 )
      off_1008032B0(a2);
    else
      free(a2);
LABEL_14:
    v11 = *(__int64 **)(a1 + 184);
    if ( v5 != v11 )
    {
      v12 = *(_DWORD *)(a1 + 24);
      do
      {
        if ( v12 != *((_DWORD *)v11 + 9) )
          break;
        v13 = *(_DWORD *)(a1 + 100);
        if ( v13 >= *(_DWORD *)(a1 + 60) )
          break;
        v15 = *v11;
        v14 = (_QWORD *)v11[1];
        *(_QWORD *)(v15 + 8) = v14;
        *v14 = v15;
        *v11 = 0;
        v11[1] = 0;
        --*(_DWORD *)(a1 + 92);
        v16 = *(__int64 ***)(a1 + 160);
        *v11 = a1 + 152;
        v11[1] = (__int64)v16;
        *v16 = v11;
        *(_QWORD *)(a1 + 160) = v11;
        *(_DWORD *)(a1 + 100) = v13 + 1;
        *(_DWORD *)(a1 + 24) = ++v12;
        v11 = *(__int64 **)(a1 + 184);
      }
      while ( v5 != v11 );
    }
  }
  else if ( off_1008032B0 )
  {
    off_1008032B0(a2);
  }
  else
  {
    free(a2);
  }
}
