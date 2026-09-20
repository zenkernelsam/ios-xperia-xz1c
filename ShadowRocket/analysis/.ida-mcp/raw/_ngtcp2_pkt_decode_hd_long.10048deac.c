// _ngtcp2_pkt_decode_hd_long @ 0x10048deac
__int64 __fastcall ngtcp2_pkt_decode_hd_long(__int64 a1, char *a2, unsigned __int64 a3)
{
  char *uint32be; // x0
  unsigned int v7; // w26
  __int64 v8; // x1
  char v9; // w28
  int v10; // w21
  unsigned __int64 v11; // x8
  unsigned __int64 v12; // x25
  unsigned __int64 v13; // x10
  char *v14; // x8
  unsigned __int64 v15; // x24
  unsigned __int64 v16; // x22
  unsigned __int8 *v18; // x8
  unsigned __int8 *v19; // x26
  __int64 uvarintlen; // x0
  unsigned __int64 v21; // x22
  char *v22; // x9
  unsigned __int64 v23; // x23
  unsigned __int64 *v24; // x0
  unsigned __int8 *v25; // x26
  __int64 v26; // x0
  unsigned __int64 v27; // [xsp+8h] [xbp-88h]
  unsigned __int64 v28; // [xsp+10h] [xbp-80h]
  __int64 v29; // [xsp+18h] [xbp-78h]
  char *v30; // [xsp+20h] [xbp-70h]
  __int64 v31; // [xsp+28h] [xbp-68h]
  unsigned __int64 v32; // [xsp+30h] [xbp-60h] BYREF
  unsigned int v33; // [xsp+3Ch] [xbp-54h] BYREF

  if ( a3 < 5 || (*a2 & 0x80000000) == 0 )
    return -201;
  uint32be = (char *)ngtcp2_get_uint32be(&v33, (unsigned int *)(a2 + 1));
  v7 = v33;
  if ( !v33 )
  {
    v9 = 0;
    v10 = 128;
LABEL_15:
    v11 = 7;
    goto LABEL_16;
  }
  v8 = (unsigned __int8)*a2;
  if ( (v8 & 0x40) != 0 )
    v9 = 1;
  else
    v9 = 3;
  uint32be = (char *)ngtcp2_pkt_get_type_long(v33, v8);
  v10 = (int)uint32be;
  if ( (int)uint32be <= 16 )
  {
    if ( !(_DWORD)uint32be )
      return -201;
    if ( (_DWORD)uint32be == 16 )
    {
      v11 = 9;
      goto LABEL_16;
    }
    goto LABEL_40;
  }
  if ( (unsigned int)((_DWORD)uint32be - 17) >= 2 )
  {
    if ( (_DWORD)uint32be == 19 )
      goto LABEL_15;
LABEL_40:
    uint32be = (char *)ngtcp2_unreachable_fail("ngtcp2_pkt.c", 229, "ngtcp2_pkt_decode_hd_long");
    goto LABEL_41;
  }
  v11 = 8;
LABEL_16:
  if ( v11 > a3 )
    return -201;
  v12 = (unsigned __int8)a2[5];
  if ( v12 > 0x14 )
    return -201;
  v13 = v11 + v12;
  if ( v11 + v12 > a3 )
    return -201;
  v14 = &a2[v12 + 6];
  v15 = (unsigned __int8)*v14;
  if ( v15 > 0x14 )
    return -201;
  v16 = v13 + v15;
  if ( v13 + v15 > a3 )
    return -201;
  if ( v10 == 19 )
    goto LABEL_34;
  v18 = (unsigned __int8 *)&v14[v15 + 1];
  if ( v10 == 16 )
  {
    v19 = v18;
    uvarintlen = ngtcp2_get_uvarintlen(v18);
    v21 = v16 + uvarintlen - 1;
    if ( a3 < v21 )
      return -201;
    v31 = uvarintlen;
    uint32be = (char *)ngtcp2_get_uvarint(&v32, v19);
    if ( a3 - v21 < v32 )
      return -201;
    if ( v32 )
      v22 = uint32be;
    else
      v22 = 0;
    if ( (v9 & 1) != 0 )
    {
      v30 = v22;
      v16 = v32 + v21;
      v27 = v32;
      v18 = (unsigned __int8 *)&uint32be[v32];
      goto LABEL_38;
    }
LABEL_41:
    sub_10052AB70(uint32be);
  }
  if ( (v9 & 1) == 0 )
  {
    if ( v10 != 128 )
      goto LABEL_41;
LABEL_34:
    v23 = 0;
    v30 = 0;
    v31 = 0;
    v28 = 0;
    v29 = 0;
    goto LABEL_35;
  }
  v30 = 0;
  v31 = 0;
  v27 = 0;
LABEL_38:
  v25 = v18;
  v26 = ngtcp2_get_uvarintlen(v18);
  v16 = v16 + v26 - 1;
  if ( v16 > a3 )
    return -201;
  v29 = v26;
  ngtcp2_get_uvarint(&v32, v25);
  v28 = v32;
  v7 = v33;
  v23 = v27;
LABEL_35:
  *(_BYTE *)(a1 + 109) = v9;
  *(_BYTE *)(a1 + 108) = v10;
  *(_DWORD *)(a1 + 104) = v7;
  *(_QWORD *)(a1 + 64) = 0;
  *(_QWORD *)(a1 + 88) = 0;
  ngtcp2_cid_init((unsigned __int64 *)a1, (__int64)(a2 + 6), v12);
  v24 = ngtcp2_cid_init((unsigned __int64 *)(a1 + 32), (__int64)&a2[v12 + 7], v15);
  *(_QWORD *)(a1 + 72) = v30;
  *(_QWORD *)(a1 + 80) = v23;
  *(_QWORD *)(a1 + 96) = v28;
  if ( v12 + 7 + v31 + v23 + v29 + v15 != v16 )
    sub_10052AB98(v24);
  return v16;
}
