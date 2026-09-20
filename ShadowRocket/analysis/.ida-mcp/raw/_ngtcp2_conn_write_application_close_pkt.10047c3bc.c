// _ngtcp2_conn_write_application_close_pkt @ 0x10047c3bc
__int64 __fastcall ngtcp2_conn_write_application_close_pkt(
        __int64 a1,
        __int64 a2,
        _BYTE *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  _QWORD *v16; // x10
  _QWORD *v17; // x9
  __int64 v18; // x26
  int v20; // w9
  unsigned __int64 v21; // x25
  unsigned __int64 v22; // x0
  __int64 v23; // x4
  __int64 v24; // x0
  __int64 v25; // x0
  _QWORD v26[10]; // [xsp+20h] [xbp-A0h] BYREF

  v16 = *(_QWORD **)(a1 + 704);
  v17 = *(_QWORD **)(a1 + 712);
  if ( v16 && *v16 == 0x3FFFFFFFFFFFFFFFLL
    || v17 && *v17 == 0x3FFFFFFFFFFFFFFFLL
    || *(_QWORD *)(a1 + 720) == 0x3FFFFFFFFFFFFFFFLL )
  {
    return -214;
  }
  v20 = *(_DWORD *)(a1 + 192);
  if ( (unsigned int)(v20 - 5) < 2 )
    return 0;
  if ( !v20 )
    return -204;
  if ( a2 )
    ngtcp2_path_copy(a2);
  v21 = sub_100478E9C(a1, a1 + 2296, a5);
  if ( a3 )
    *a3 = 0;
  if ( *(_DWORD *)(a1 + 9992) )
  {
    v22 = sub_100478FE8(a1, a1 + 2296);
    if ( v21 >= v22 )
      v21 = v22;
  }
  if ( (*(_BYTE *)(a1 + 9984) & 0x80) != 0 )
  {
    v18 = 0;
LABEL_26:
    if ( *(_DWORD *)(a1 + 192) == 4 )
    {
      if ( !*(_QWORD *)(a1 + 952) )
        sub_1005296A8();
    }
    else if ( !*(_DWORD *)(a1 + 9992) || !*(_QWORD *)(a1 + 952) )
    {
LABEL_33:
      *(_DWORD *)(a1 + 192) = 5;
      return v18;
    }
    v26[0] = 29;
    v26[1] = a6;
    v26[2] = 0;
    v26[3] = a8;
    v26[4] = a7;
    v25 = ngtcp2_conn_write_single_frame_pkt(a1, (__int64)a3, a4, v21, 64, 0, a1 + 2304, v26, 0, 0, a9);
    if ( v25 < 0 )
      return v25;
    v18 += v25;
    if ( !v18 )
      return -202;
    goto LABEL_33;
  }
  if ( *(_QWORD *)(*(_QWORD *)(a1 + 712) + 232LL) )
    v23 = 18;
  else
    v23 = 16;
  v24 = sub_10047C248(a1, a3, a4, v21, v23, 12, 0, 0, a9);
  v18 = v24;
  if ( (v24 & 0x8000000000000000LL) == 0 )
  {
    a4 += v24;
    v21 -= v24;
    goto LABEL_26;
  }
  return v18;
}
