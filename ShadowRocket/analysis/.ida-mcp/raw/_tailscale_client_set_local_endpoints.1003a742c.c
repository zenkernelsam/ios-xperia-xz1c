// _tailscale_client_set_local_endpoints @ 0x1003a742c
__int64 __fastcall tailscale_client_set_local_endpoints(__int64 a1, __int64 a2, unsigned int a3)
{
  __int64 result; // x0
  __int64 v7; // x27
  int *v8; // x24
  int v9; // w14
  __int64 v10; // x8
  __int64 v11; // x16
  char v12; // w13
  __int64 v13; // x9
  __int64 v14; // x10
  __int64 v15; // x15
  int v16; // w17
  __int64 v17; // x14
  __int128 *v18; // x16
  __int128 v19; // q0
  __int128 v20; // q1
  __int128 v21; // q3
  __int128 v22; // q0
  __int128 v23; // q1
  __int128 v24; // q2
  __int64 v25; // x25
  __int64 v26; // x23
  __int128 *v27; // x22
  int v28; // w9
  __int64 v29; // x26
  __int64 v30; // x21
  __int64 v31; // x8
  __int64 v32; // x9
  __int128 v33; // q0
  __int128 v34; // q1
  __int128 v35; // q3
  __int128 v36; // q0
  __int128 v37; // q1
  __int128 v38; // q2
  char v39; // [xsp+Ch] [xbp-54h]

  result = 0;
  if ( !a1 || (a3 & 0x80000000) != 0 )
    return result;
  if ( !a2 && a3 )
    return 0;
  if ( *(_BYTE *)(a1 + 542871) == 1 )
    return sub_1003A49D0(a1);
  v7 = a3 >= 0x10 ? 16LL : a3;
  if ( (sub_1003A76F4(a1, a2, v7, 1) & 1) != 0 )
    return 0;
  v8 = (int *)(a1 + 538600);
  *(_WORD *)(a1 + 542868) = 0;
  v9 = *(_DWORD *)(a1 + 538600);
  if ( v9 < 1 )
  {
LABEL_26:
    v39 = 0;
    if ( !a3 )
      goto LABEL_40;
    goto LABEL_27;
  }
  v10 = 0;
  v11 = 0;
  v12 = 0;
  v13 = a1 + 538584;
  v14 = a1 + 536664;
  do
  {
    if ( *(_BYTE *)(v13 + v11) == 1 )
    {
      while ( 1 )
      {
        v15 = v11 + 1;
        if ( v11 + 1 >= v9 )
          goto LABEL_24;
        v16 = *(unsigned __int8 *)(a1 + 538585 + v11++);
        if ( v16 != 1 )
        {
          v12 = 1;
          goto LABEL_20;
        }
      }
    }
    v15 = v11;
LABEL_20:
    if ( v15 != v10 )
    {
      v17 = v14 + 120 * v10;
      v18 = (__int128 *)(v14 + 120 * v15);
      v19 = *v18;
      v20 = v18[1];
      v21 = v18[3];
      *(_OWORD *)(v17 + 32) = v18[2];
      *(_OWORD *)(v17 + 48) = v21;
      *(_OWORD *)v17 = v19;
      *(_OWORD *)(v17 + 16) = v20;
      v22 = v18[4];
      v23 = v18[5];
      v24 = v18[6];
      *(_QWORD *)(v17 + 112) = *((_QWORD *)v18 + 14);
      *(_OWORD *)(v17 + 80) = v23;
      *(_OWORD *)(v17 + 96) = v24;
      *(_OWORD *)(v17 + 64) = v22;
      *(_BYTE *)(v13 + v10) = *(_BYTE *)(v13 + v15);
      v9 = *v8;
    }
    ++v10;
    v11 = v15 + 1;
  }
  while ( v15 + 1 < v9 );
  if ( (v12 & 1) == 0 )
    goto LABEL_26;
LABEL_24:
  *v8 = v10;
  v39 = 1;
  *(_BYTE *)(a1 + 538604) = 1;
  if ( a3 )
  {
LABEL_27:
    v25 = 0;
    v26 = a1 + 536664;
    do
    {
      v27 = (__int128 *)(a2 + 120 * v25);
      if ( *((_BYTE *)v27 + 112) == 1 && (unsigned int)(*(_DWORD *)v27 - 1) <= 1 )
      {
        v28 = *v8;
        if ( *v8 < 1 )
        {
          v31 = v28;
        }
        else
        {
          v29 = 0;
          v30 = v26;
          do
          {
            if ( endpoint_addr_equal(v26, a2 + 120 * v25) )
            {
              v26 = v30;
              goto LABEL_39;
            }
            ++v29;
            v28 = *v8;
            v26 += 120;
          }
          while ( v29 < *v8 );
          v26 = v30;
          if ( v28 > 15 )
            goto LABEL_39;
          v31 = v28;
        }
        *v8 = v28 + 1;
        v32 = v26 + 120LL * (int)v31;
        v33 = *v27;
        v34 = v27[1];
        v35 = v27[3];
        *(_OWORD *)(v32 + 32) = v27[2];
        *(_OWORD *)(v32 + 48) = v35;
        *(_OWORD *)v32 = v33;
        *(_OWORD *)(v32 + 16) = v34;
        v36 = v27[4];
        v37 = v27[5];
        v38 = v27[6];
        *(_QWORD *)(v32 + 112) = *((_QWORD *)v27 + 14);
        *(_OWORD *)(v32 + 80) = v37;
        *(_OWORD *)(v32 + 96) = v38;
        *(_OWORD *)(v32 + 64) = v36;
        *(_BYTE *)(a1 + 538584 + v31) = 1;
        v39 = 1;
        *(_BYTE *)(a1 + 538604) = 1;
      }
LABEL_39:
      ++v25;
    }
    while ( v25 != v7 );
  }
LABEL_40:
  if ( (v39 & 1) == 0 )
    return 0;
  if ( *(_QWORD *)a1 )
    magicsock_set_self_endpoints(*(_QWORD *)a1, (__int128 *)(a1 + 536664), *v8);
  return 1;
}
