// _ip6_frag @ 0x10043f45c
__int64 __fastcall ip6_frag(__int64 *a1, __int64 a2, __int64 a3)
{
  __int16 destination_mtu; // w0
  __int16 v5; // w8
  unsigned __int16 v6; // w27
  __int16 v7; // w28
  __int64 v8; // x22
  unsigned __int16 v9; // w25
  unsigned __int16 v10; // w20
  int v11; // w19
  __int64 v12; // x0
  __int64 v13; // x23
  __int64 v14; // x8
  __int128 v15; // q0
  __int128 v16; // q1
  __int64 v17; // x26
  unsigned __int16 v18; // w20
  __int64 v19; // x0
  __int64 v20; // x24
  __int64 v21; // x0
  __int64 v22; // x1
  __int64 v23; // x25
  unsigned int v24; // w8
  unsigned __int16 v27; // [xsp+4h] [xbp-6Ch]
  __int128 *v30; // [xsp+18h] [xbp-58h]

  destination_mtu = nd6_get_destination_mtu(a3, a2);
  ++dword_10080452C;
  v5 = *((_WORD *)a1 + 8);
  v6 = v5 - 40;
  if ( v5 == 40 )
    return 0;
  v7 = 0;
  LOWORD(v8) = 0;
  v9 = (destination_mtu & 0xFFF8) - 48;
  v30 = (__int128 *)a1[1];
  v10 = 40;
  v27 = v9;
  while ( 1 )
  {
    if ( v6 >= (unsigned int)v9 )
      v11 = v9;
    else
      v11 = v6;
    v12 = pbuf_alloc(0, 48, 640);
    if ( !v12 )
      return (unsigned int)-1;
    v13 = v12;
    v14 = *(_QWORD *)(v12 + 8);
    v15 = *v30;
    v16 = v30[1];
    *(_QWORD *)(v14 + 32) = *((_QWORD *)v30 + 4);
    *(_OWORD *)v14 = v15;
    *(_OWORD *)(v14 + 16) = v16;
    v17 = *(_QWORD *)(v12 + 8);
    a1[1] += v10;
    *((_WORD *)a1 + 9) -= v10;
    *((_WORD *)a1 + 8) -= v10;
    if ( v9 )
      break;
LABEL_17:
    v9 = v27;
    *(_BYTE *)(v17 + 40) = *((_BYTE *)v30 + 6);
    *(_BYTE *)(v17 + 41) = 0;
    v24 = v7 & 0xFFF8;
    if ( v6 > (unsigned int)v27 )
      ++v24;
    *(_WORD *)(v17 + 42) = __rev16(v24);
    *(_DWORD *)(v17 + 44) = bswap32(dword_10080452C);
    *(_BYTE *)(v17 + 6) = 44;
    *(_WORD *)(v17 + 4) = bswap32(v11 + 8) >> 16;
    (*(void (__fastcall **)(__int64, __int64, __int64))(a2 + 184))(a2, v13, a3);
    pbuf_free(v13);
    v6 -= v11;
    v7 += v11;
    v10 = v8;
    if ( !v6 )
      return 0;
  }
  v18 = v11;
  while ( 1 )
  {
    v8 = v18 >= (unsigned int)*((unsigned __int16 *)a1 + 9) ? *((unsigned __int16 *)a1 + 9) : v18;
    if ( *((_WORD *)a1 + 9) )
      break;
LABEL_16:
    a1 = (__int64 *)*a1;
    if ( !v18 )
      goto LABEL_17;
  }
  v19 = memp_malloc(3);
  if ( !v19 )
    goto LABEL_22;
  v20 = v19;
  v21 = pbuf_alloced_custom(0, v8, 65, v19, a1[1], v8);
  if ( v21 )
  {
    v23 = v21;
    pbuf_ref(a1, v22);
    *(_QWORD *)(v20 + 24) = sub_10043F680;
    *(_QWORD *)(v20 + 32) = a1;
    pbuf_cat(v13, v23);
    v18 -= v8;
    if ( !v18 )
      goto LABEL_17;
    goto LABEL_16;
  }
  memp_free(3, v20);
LABEL_22:
  pbuf_free(v13);
  return (unsigned int)-1;
}
