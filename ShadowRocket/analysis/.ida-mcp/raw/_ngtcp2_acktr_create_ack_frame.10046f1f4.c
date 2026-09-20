// _ngtcp2_acktr_create_ack_frame @ 0x10046f1f4
unsigned __int64 __fastcall ngtcp2_acktr_create_ack_frame(
        __int64 a1,
        _QWORD *a2,
        int a3,
        unsigned __int64 a4,
        __int64 a5,
        char a6)
{
  unsigned __int64 v7; // x9
  unsigned __int64 v8; // x10
  unsigned __int64 v9; // x8
  unsigned __int64 result; // x0
  __int64 v17; // x0
  __int64 v18; // x1
  __int64 v19; // x20
  __int64 v20; // x21
  __int64 v21; // x8
  __int64 v22; // x9
  __int64 *v23; // x10
  __int64 v24; // x9
  __int64 v25; // x8
  __int64 v26; // x10
  __int64 v27; // x10
  unsigned __int64 v28; // x9
  unsigned __int64 v29; // x10
  __int64 v30; // x9
  __int64 *v31; // x10
  __int64 v32; // x11
  __int64 *v33; // x13
  __int64 v34; // x12
  __int64 v35; // x14
  __int64 v36; // x8

  if ( (*(_WORD *)(a1 + 776) & 1) != 0 )
    a5 = 0;
  v7 = *(_QWORD *)(a1 + 696);
  v8 = ~a5;
  v9 = a5 + v7;
  if ( v7 >= v8 || v9 > a4 )
    return 0xFFFFFFFFLL;
  v17 = ngtcp2_ksl_begin(a1 + 560);
  v19 = v17;
  v20 = v18;
  if ( v18 == *(_DWORD *)(v17 + 280) && !*(_QWORD *)v17 )
  {
    *(_WORD *)(a1 + 776) &= 0xFEFCu;
    *(_QWORD *)(a1 + 696) = -1;
    *(_QWORD *)(a1 + 704) = 0;
    return 0xFFFFFFFFLL;
  }
  result = ngtcp2_ksl_len(a1 + 560);
  v21 = *(_QWORD *)(a1 + 728);
  v22 = *(_QWORD *)(a1 + 736);
  if ( *(_OWORD *)(a1 + 728) == 0 )
  {
    if ( !*(_QWORD *)(a1 + 744) )
    {
      *a2 = 2;
      goto LABEL_16;
    }
    v22 = 0;
  }
  *a2 = 3;
  a2[4] = v21;
  a2[5] = v22;
  a2[6] = *(_QWORD *)(a1 + 744);
LABEL_16:
  a2[8] = 0;
  v23 = (__int64 *)(*(_QWORD *)(v19 + 272) + v20 * *(unsigned __int16 *)(v19 + 284));
  v24 = *v23;
  v25 = *(_QWORD *)(a1 + 712);
  if ( *v23 == v25 )
  {
    v26 = v23[1] - 1;
    v25 = v24 - v26;
    a2[1] = v24;
    a2[7] = v26;
    if ( ++v20 == *(_DWORD *)(v19 + 280) && *(_QWORD *)v19 )
    {
      v20 = 0;
      v19 = *(_QWORD *)v19;
    }
    --result;
  }
  else if ( v24 + 1 == v25 )
  {
    v27 = v23[1];
    a2[1] = v25;
    a2[7] = v27;
    if ( ++v20 == *(_DWORD *)(v19 + 280) && *(_QWORD *)v19 )
    {
      v20 = 0;
      v19 = *(_QWORD *)v19;
    }
    --result;
    v25 -= v27;
  }
  else
  {
    if ( v24 >= v25 )
      sub_1005278D0(result);
    a2[1] = v25;
    a2[7] = 0;
  }
  if ( a3 == 64 )
  {
    v28 = a4 - *(_QWORD *)(a1 + 720);
    v29 = (v28 / 0x3E8) >> a6;
  }
  else
  {
    v28 = 0;
    v29 = 0;
  }
  a2[2] = v29;
  a2[3] = v28;
  v30 = 32;
  if ( result < 0x20 )
    v30 = result;
  if ( result )
  {
    v31 = (__int64 *)(a2[9] + 8LL);
    v32 = 1;
    do
    {
      v33 = (__int64 *)(*(_QWORD *)(v19 + 272) + v20 * *(unsigned __int16 *)(v19 + 284));
      a2[8] = v32;
      v34 = *v33;
      v35 = v25 - *v33 - 2;
      v36 = v33[1] - 1;
      *(v31 - 1) = v35;
      *v31 = v36;
      if ( ++v20 == *(_DWORD *)(v19 + 280) )
      {
        if ( *(_QWORD *)v19 )
        {
          v20 = 0;
          v19 = *(_QWORD *)v19;
        }
      }
      v25 = v34 - v36;
      ++v32;
      v31 += 2;
      --v30;
    }
    while ( v30 );
    return 0;
  }
  return result;
}
