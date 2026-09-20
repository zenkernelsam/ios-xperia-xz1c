// _ikcp_send @ 0x1003f6ce0
__int64 __fastcall ikcp_send(__int64 a1, char *a2, int a3)
{
  unsigned int v3; // w8
  int v4; // w19
  _DWORD *v7; // x23
  unsigned int v8; // w9
  bool v9; // cf
  int v10; // w8
  __int64 v11; // x22
  __int64 v12; // x8
  _QWORD *v13; // x0
  _QWORD *v14; // x24
  _QWORD *v15; // x8
  _QWORD *v16; // x8
  __int64 v17; // x9
  signed int v18; // w8
  bool v19; // cc
  int v20; // w25
  __int64 (__fastcall *v21)(size_t); // x28
  int v22; // w27
  size_t v23; // x0
  _DWORD *v24; // x24
  int v25; // w8
  _QWORD *v26; // x8

  v3 = *(_DWORD *)(a1 + 8);
  if ( !v3 )
    sub_100524CE8();
  v4 = a3;
  if ( a3 < 0 )
    return 0xFFFFFFFFLL;
  if ( *(_DWORD *)(a1 + 244) )
  {
    if ( a1 + 136 != *(_QWORD *)(a1 + 136)
      && (v7 = *(_DWORD **)(a1 + 144), v8 = v7[11], v9 = v3 >= v8, v10 = v3 - v8, v10 != 0 && v9) )
    {
      if ( v10 >= a3 )
        v11 = (unsigned int)a3;
      else
        v11 = (unsigned int)v10;
      v12 = (int)(v11 + v8);
      if ( off_1008032A8 )
        v13 = (_QWORD *)off_1008032A8(v12 + 72);
      else
        v13 = malloc(v12 + 72);
      v14 = v13;
      if ( !v13 )
        sub_100524C98();
      v15 = *(_QWORD **)(a1 + 144);
      *v13 = a1 + 136;
      v13[1] = v15;
      *v15 = v13;
      *(_QWORD *)(a1 + 144) = v13;
      memcpy(v13 + 8, v7 + 16, (unsigned int)v7[11]);
      if ( a2 )
      {
        memcpy((char *)v14 + (unsigned int)v7[11] + 64, a2, (int)v11);
        a2 += (int)v11;
      }
      *((_DWORD *)v14 + 11) = v7[11] + v11;
      *((_DWORD *)v14 + 6) = 0;
      v17 = *(_QWORD *)v7;
      v16 = (_QWORD *)*((_QWORD *)v7 + 1);
      *(_QWORD *)(v17 + 8) = v16;
      *v16 = v17;
      *(_QWORD *)v7 = v7;
      *((_QWORD *)v7 + 1) = v7;
      if ( off_1008032B0 )
        off_1008032B0(v7);
      else
        free(v7);
      v4 -= v11;
    }
    else
    {
      v11 = 0;
    }
    if ( v4 < 1 )
      return v11;
    v3 = *(_DWORD *)(a1 + 8);
  }
  else
  {
    v11 = 0;
  }
  if ( v4 <= (int)v3 )
  {
    v18 = 1;
  }
  else
  {
    v18 = (v4 + v3 - 1) / v3;
    if ( v18 >= 128 )
    {
      if ( *(_DWORD *)(a1 + 244) )
        v19 = (int)v11 <= 0;
      else
        v19 = 1;
      if ( v19 )
        return 4294967294LL;
      else
        return (unsigned int)v11;
    }
  }
  if ( (unsigned int)v18 <= 1 )
    v18 = 1;
  v20 = v18 - 1;
  if ( v18 >= 1 )
  {
    v21 = off_1008032A8;
    do
    {
      if ( v4 >= *(_DWORD *)(a1 + 8) )
        v22 = *(_DWORD *)(a1 + 8);
      else
        v22 = v4;
      v23 = v22 + 72LL;
      if ( v21 )
      {
        v24 = (_DWORD *)v21(v23);
        v21 = off_1008032A8;
        if ( !v24 )
          goto LABEL_56;
      }
      else
      {
        v24 = malloc(v23);
        if ( !v24 )
LABEL_56:
          sub_100524CC0();
      }
      if ( a2 && v4 >= 1 )
        memcpy(v24 + 16, a2, v22);
      v24[11] = v22;
      if ( *(_DWORD *)(a1 + 244) )
        v25 = 0;
      else
        v25 = v20;
      v24[6] = v25;
      v26 = *(_QWORD **)(a1 + 144);
      *(_QWORD *)v24 = a1 + 136;
      *((_QWORD *)v24 + 1) = v26;
      *v26 = v24;
      *(_QWORD *)(a1 + 144) = v24;
      ++*(_DWORD *)(a1 + 104);
      if ( a2 )
        a2 += v22;
      else
        a2 = 0;
      v4 -= v22;
      v11 = (unsigned int)(v22 + v11);
      --v20;
    }
    while ( v20 != -1 );
  }
  return v11;
}
