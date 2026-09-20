// _tcp_split_unsent_seg @ 0x1004461cc
__int64 __fastcall tcp_split_unsent_seg(__int64 a1, unsigned int a2)
{
  __int64 v2; // x22
  unsigned int v4; // w8
  unsigned __int16 v5; // w23
  unsigned __int8 v7; // w24
  __int64 v8; // x25
  char *v9; // x0
  __int64 v10; // x21
  __int64 v11; // x8
  unsigned int v12; // w25
  __int64 v13; // x0
  __int64 v14; // x20
  __int16 v15; // w0
  char v16; // w8

  v2 = *(_QWORD *)(a1 + 168);
  if ( !v2 )
    return (unsigned int)-1;
  if ( !a2 )
    return (unsigned int)-6;
  v4 = *(unsigned __int16 *)(v2 + 16);
  v5 = v4 - a2;
  if ( v4 <= a2 )
    return 0;
  v7 = *(_BYTE *)(v2 + 18);
  v8 = 4LL * (v7 & 1);
  v9 = pbuf_alloc(0x3Cu, (unsigned __int16)(v5 + v8), 640);
  if ( !v9 )
    return (unsigned int)-1;
  v10 = (__int64)v9;
  if ( (unsigned int)pbuf_copy_partial(
                       *(__int64 ***)(v2 + 8),
                       *((_QWORD *)v9 + 1) + v8,
                       v5,
                       *(_WORD *)(*(_QWORD *)(v2 + 8) + 16LL) + (unsigned __int16)a2 - *(_WORD *)(v2 + 16)) != v5 )
  {
    pbuf_free(v10);
    return (unsigned int)-1;
  }
  v11 = *(_QWORD *)(v2 + 24);
  v12 = *(unsigned __int16 *)(v11 + 12);
  v13 = sub_1004460E4(a1, v10, (v12 >> 8) & 9, bswap32(*(_DWORD *)(v11 + 4)) + a2, v7);
  if ( !v13 )
    return (unsigned int)-1;
  v14 = v13;
  *(_WORD *)(a1 + 158) -= pbuf_clen(*(_QWORD **)(v2 + 8));
  pbuf_realloc(*(_QWORD *)(v2 + 8), (unsigned __int16)(*(_WORD *)(*(_QWORD *)(v2 + 8) + 16LL) - v5));
  *(_WORD *)(v2 + 16) -= v5;
  *(_WORD *)(*(_QWORD *)(v2 + 24) + 12LL) |= v12 & 0x3600;
  *(_WORD *)(a1 + 158) += pbuf_clen(*(_QWORD **)(v2 + 8));
  v15 = pbuf_clen(*(_QWORD **)(v14 + 8));
  v16 = 0;
  *(_WORD *)(a1 + 158) += v15;
  *(_QWORD *)v14 = *(_QWORD *)v2;
  *(_QWORD *)v2 = v14;
  return (unsigned int)v16;
}
