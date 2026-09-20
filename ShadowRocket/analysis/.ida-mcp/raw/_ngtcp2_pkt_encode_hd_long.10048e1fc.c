// _ngtcp2_pkt_encode_hd_long @ 0x10048e1fc
__int64 __fastcall ngtcp2_pkt_encode_hd_long(_BYTE *a1, unsigned __int64 a2, __int64 a3)
{
  unsigned __int64 v6; // x19
  int v7; // w8
  char v8; // w8
  _BYTE *v9; // x0
  _BYTE *v10; // x0
  _BYTE *v11; // x0
  __int64 v12; // x2
  int v13; // w8
  __int64 v14; // x2
  _BYTE *v15; // x0

  v6 = *(_QWORD *)a3 + *(_QWORD *)(a3 + 32) + 7LL;
  v7 = *(unsigned __int8 *)(a3 + 108);
  if ( v7 != 19 )
  {
    v6 += *(_QWORD *)(a3 + 88) + 4LL;
    if ( v7 == 16 )
      v6 += ngtcp2_put_uvarintlen(*(_QWORD *)(a3 + 80), a2) + *(_QWORD *)(a3 + 80);
  }
  if ( v6 > a2 )
    return -202;
  v8 = (*(_BYTE *)(a3 + 88) - 1)
     | (16 * ngtcp2_pkt_versioned_type(*(unsigned int *)(a3 + 104), *(unsigned __int8 *)(a3 + 108)))
     | 0x80;
  *a1 = v8;
  if ( (*(_BYTE *)(a3 + 109) & 2) == 0 )
    *a1 = v8 | 0x40;
  v9 = (_BYTE *)ngtcp2_put_uint32be((__int64)(a1 + 1), *(_DWORD *)(a3 + 104));
  *v9 = *(_QWORD *)a3;
  v10 = v9 + 1;
  if ( *(_QWORD *)a3 )
    v10 = (_BYTE *)ngtcp2_cpymem(v10, a3 + 8, *(_QWORD *)a3);
  *v10 = *(_QWORD *)(a3 + 32);
  v11 = v10 + 1;
  v12 = *(_QWORD *)(a3 + 32);
  if ( v12 )
    v11 = (_BYTE *)ngtcp2_cpymem(v11, a3 + 40, v12);
  v13 = *(unsigned __int8 *)(a3 + 108);
  if ( v13 == 16 )
  {
    v11 = (_BYTE *)ngtcp2_put_uvarint(v11, *(_QWORD *)(a3 + 80));
    v14 = *(_QWORD *)(a3 + 80);
    if ( v14 )
      v11 = (_BYTE *)ngtcp2_cpymem(v11, *(_QWORD *)(a3 + 72), v14);
    v13 = *(unsigned __int8 *)(a3 + 108);
  }
  if ( v13 != 19 )
  {
    v15 = (_BYTE *)ngtcp2_put_uvarint30(v11, *(_DWORD *)(a3 + 96));
    v11 = (_BYTE *)ngtcp2_put_pkt_num(v15, *(_QWORD *)(a3 + 64), *(_QWORD *)(a3 + 88));
  }
  if ( v11 - a1 != v6 )
    sub_10052AC10();
  return v6;
}
