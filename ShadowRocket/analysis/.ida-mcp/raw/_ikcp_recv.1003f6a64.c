// _ikcp_recv @ 0x1003f6a64
__int64 __fastcall ikcp_recv(__int64 a1, char *a2, int a3)
{
  _DWORD *v4; // x25
  __int64 v7; // x0
  int v8; // w3
  int v9; // w4
  int v10; // w5
  int v11; // w6
  int v12; // w7
  __int64 v13; // x19
  unsigned int v14; // w8
  int v15; // w28
  _DWORD *v16; // x24
  _DWORD *v17; // x27
  __int64 v18; // x23
  int v19; // w26
  _QWORD *v20; // x8
  __int64 v21; // x9
  __int64 *v22; // x10
  int v23; // w9
  unsigned int v24; // w11
  _QWORD *v25; // x12
  __int64 v26; // x13
  __int64 **v27; // x12
  unsigned int v29; // [xsp+8h] [xbp-58h]
  unsigned int v30; // [xsp+Ch] [xbp-54h]

  if ( !a1 )
    sub_100524C48();
  v4 = (_DWORD *)(a1 + 152);
  if ( a1 + 152 == *(_QWORD *)(a1 + 152) )
    return 0xFFFFFFFFLL;
  v7 = ikcp_peeksize(a1);
  if ( (v7 & 0x80000000) != 0 )
    return 4294967294LL;
  v13 = v7;
  if ( a3 >= 0 )
    v14 = a3;
  else
    v14 = -a3;
  if ( (unsigned int)v7 > v14 )
    return 4294967293LL;
  v15 = 0;
  v29 = *(_DWORD *)(a1 + 60);
  v30 = *(_DWORD *)(a1 + 100);
  v16 = *(_DWORD **)(a1 + 152);
  do
  {
    if ( v16 == v4 )
      break;
    v17 = *(_DWORD **)v16;
    if ( a2 )
    {
      v7 = (__int64)memcpy(a2, v16 + 16, (unsigned int)v16[11]);
      v18 = (unsigned int)v16[11];
      a2 += v18;
    }
    else
    {
      LODWORD(v18) = v16[11];
    }
    v19 = v16[6];
    if ( (*(_BYTE *)(a1 + 248) & 8) != 0 && *(_QWORD *)(a1 + 264) )
      v7 = ikcp_log(a1, 8, "recv sn=%lu", v8, v9, v10, v11, v12, v16[9]);
    if ( (a3 & 0x80000000) == 0 )
    {
      v21 = *(_QWORD *)v16;
      v20 = (_QWORD *)*((_QWORD *)v16 + 1);
      *(_QWORD *)(v21 + 8) = v20;
      *v20 = v21;
      *(_QWORD *)v16 = 0;
      *((_QWORD *)v16 + 1) = 0;
      if ( off_1008032B0 )
        v7 = off_1008032B0(v16);
      else
        free(v16);
      --*(_DWORD *)(a1 + 100);
    }
    v15 += v18;
    v16 = v17;
  }
  while ( v19 );
  if ( v15 != (_DWORD)v13 )
    sub_100524C20(v7);
  v22 = *(__int64 **)(a1 + 184);
  if ( (__int64 *)(a1 + 184) != v22 )
  {
    v23 = *(_DWORD *)(a1 + 24);
    do
    {
      if ( v23 != *((_DWORD *)v22 + 9) )
        break;
      v24 = *(_DWORD *)(a1 + 100);
      if ( v24 >= *(_DWORD *)(a1 + 60) )
        break;
      v26 = *v22;
      v25 = (_QWORD *)v22[1];
      *(_QWORD *)(v26 + 8) = v25;
      *v25 = v26;
      *v22 = 0;
      v22[1] = 0;
      --*(_DWORD *)(a1 + 92);
      v27 = *(__int64 ***)(a1 + 160);
      *v22 = (__int64)v4;
      v22[1] = (__int64)v27;
      *v27 = v22;
      *(_QWORD *)(a1 + 160) = v22;
      *(_DWORD *)(a1 + 100) = v24 + 1;
      *(_DWORD *)(a1 + 24) = ++v23;
      v22 = *(__int64 **)(a1 + 184);
    }
    while ( (__int64 *)(a1 + 184) != v22 );
  }
  if ( v30 >= v29 && *(_DWORD *)(a1 + 100) < *(_DWORD *)(a1 + 60) )
    *(_DWORD *)(a1 + 72) |= 2u;
  return v13;
}
