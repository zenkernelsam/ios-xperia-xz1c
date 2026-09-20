// _ngtcp2_transport_params_encode_versioned @ 0x100498738
__int64 __fastcall ngtcp2_transport_params_encode_versioned(char *a1, unsigned __int64 a2, int a3, __int64 a4)
{
  _OWORD *v6; // x20
  _BYTE *v7; // x28
  _QWORD *v8; // x19
  __int64 *v9; // x27
  unsigned __int64 *v10; // x24
  __int64 v11; // x21
  __int64 v12; // x1
  unsigned __int64 v13; // x21
  __int64 v14; // x22
  __int64 v15; // x1
  size_t v16; // x8
  unsigned __int64 v17; // x25
  __int64 v18; // x22
  __int64 v19; // x1
  __int64 v20; // x22
  __int64 v21; // x1
  __int64 v22; // x22
  __int64 v23; // x1
  __int64 v24; // x1
  __int64 v25; // x1
  unsigned __int64 v26; // x19
  _BYTE *v27; // x27
  char *v28; // x28
  __int64 v29; // x26
  __int64 v30; // x1
  __int64 v31; // x0
  unsigned __int64 v32; // x8
  char *v33; // x0
  _BYTE *v34; // x0
  char *v35; // x0
  _BYTE *v36; // x0
  char *v37; // x0
  char *v38; // x0
  __int16 v39; // w1
  char *v40; // x0
  char *v41; // x0
  __int16 v42; // w1
  _BYTE *v43; // x0
  char *v44; // x0
  _BYTE *v45; // x0
  _BYTE *v46; // x0
  _BYTE *v47; // x0
  __int64 v48; // x0
  size_t v49; // x2
  _QWORD *v51; // [xsp+0h] [xbp-1D0h]
  __int64 *v52; // [xsp+8h] [xbp-1C8h]
  _OWORD v53[6]; // [xsp+10h] [xbp-1C0h] BYREF
  _OWORD v54[9]; // [xsp+70h] [xbp-160h] BYREF
  _QWORD v55[3]; // [xsp+100h] [xbp-D0h] BYREF
  __int128 v56; // [xsp+118h] [xbp-B8h] BYREF
  __int64 v57; // [xsp+128h] [xbp-A8h]
  _OWORD v58[3]; // [xsp+130h] [xbp-A0h] BYREF
  __int64 v59; // [xsp+160h] [xbp-70h]

  if ( a3 == 1 )
  {
    v6 = (_OWORD *)a4;
    v7 = (_BYTE *)(a4 + 290);
    v8 = (_QWORD *)(a4 + 248);
    v9 = (__int64 *)(a4 + 264);
    v10 = (unsigned __int64 *)(a4 + 96);
    if ( *(_BYTE *)(a4 + 290) )
    {
      v11 = ngtcp2_put_uvarintlen(0, a2);
      v13 = ngtcp2_put_uvarintlen(*v10, v12) + v11 + *v10;
    }
    else
    {
      v13 = 0;
    }
  }
  else
  {
    v13 = 0;
    v59 = 0;
    v6 = v53;
    v7 = (char *)v58 + 2;
    v8 = &v55[1];
    v9 = (__int64 *)&v56;
    v57 = 0;
    memset(v58, 0, sizeof(v58));
    v55[0] = 0;
    memset(v54, 0, sizeof(v54));
    memset(v53, 0, sizeof(v53));
    *(_OWORD *)&v55[1] = xmmword_10066FD50;
    v10 = (unsigned __int64 *)v54;
    v56 = xmmword_10066FD60;
  }
  if ( *((_BYTE *)v6 + 288) )
  {
    v14 = ngtcp2_put_uvarintlen(2u, a2);
    v13 += v14 + ngtcp2_put_uvarintlen(0x10u, v15) + 16;
  }
  if ( *((_BYTE *)v6 + 293) )
  {
    v16 = *(_QWORD *)v6;
    if ( !*(_QWORD *)v6 )
      sub_10052C2B8();
    if ( v16 >= 0x15 )
      sub_10052C290();
    v17 = v16 + 41;
    v18 = ngtcp2_put_uvarintlen(0xDu, a2);
    v13 += v17 + v18 + ngtcp2_put_uvarintlen(v17, v19);
  }
  else
  {
    v17 = 0;
  }
  if ( *((_BYTE *)v6 + 292) )
  {
    v20 = ngtcp2_put_uvarintlen(0x10u, a2);
    v13 += v20 + *((_QWORD *)v6 + 20) + ngtcp2_put_uvarintlen(*((_QWORD *)v6 + 20), v21);
  }
  if ( *((_BYTE *)v6 + 291) )
  {
    v22 = ngtcp2_put_uvarintlen(0xFu, a2);
    v13 += v22 + *((_QWORD *)v6 + 16) + ngtcp2_put_uvarintlen(*((_QWORD *)v6 + 16), v23);
  }
  if ( *((_QWORD *)v6 + 24) )
    v13 += sub_100498DD0(5);
  if ( *((_QWORD *)v6 + 25) )
    v13 += sub_100498DD0(6);
  if ( *((_QWORD *)v6 + 26) )
    v13 += sub_100498DD0(7);
  if ( *((_QWORD *)v6 + 27) )
    v13 += sub_100498DD0(4);
  if ( *((_QWORD *)v6 + 28) )
    v13 += sub_100498DD0(8);
  if ( *((_QWORD *)v6 + 29) )
    v13 += sub_100498DD0(9);
  if ( *v8 != 65527 )
    v13 += sub_100498DD0(3);
  v24 = *v9;
  if ( *v9 != 3 )
    v13 += sub_100498DD0(10);
  if ( *((_BYTE *)v6 + 289) )
    v13 += ngtcp2_put_uvarintlen(0xCu, v24) + 1;
  if ( *((_QWORD *)v6 + 34) != 25000000 )
    v13 += sub_100498DD0(11);
  if ( *((_QWORD *)v6 + 30) )
    v13 += sub_100498DD0(1);
  if ( (*((_QWORD *)v6 + 32) | 2LL) != 2 )
    v13 += sub_100498DD0(14);
  v25 = *((_QWORD *)v6 + 35);
  if ( v25 )
    v13 += sub_100498DD0(32);
  v52 = v9;
  if ( *((_BYTE *)v6 + 310) )
    v13 += ngtcp2_put_uvarintlen(0x2AB2u, v25) + 1;
  v51 = v8;
  if ( !*((_BYTE *)v6 + 336) )
  {
    v26 = 0;
    if ( a1 )
      goto LABEL_50;
LABEL_49:
    if ( !a2 )
      return v13;
    goto LABEL_50;
  }
  v26 = *((_QWORD *)v6 + 41) + 4LL;
  v27 = v7;
  v28 = a1;
  v29 = ngtcp2_put_uvarintlen(0x11u, v25);
  v31 = ngtcp2_put_uvarintlen(v26, v30);
  v32 = v29 + v13;
  a1 = v28;
  v7 = v27;
  v13 = v32 + v26 + v31;
  if ( !a1 )
    goto LABEL_49;
LABEL_50:
  if ( v13 > a2 )
    return -202;
  v33 = a1;
  if ( *v7 )
    v33 = (char *)sub_100498E14(a1, 0, v10);
  if ( *((_BYTE *)v6 + 288) )
  {
    v34 = (_BYTE *)ngtcp2_put_uvarint(v33, 2u);
    v35 = (char *)ngtcp2_put_uvarint(v34, 0x10u);
    v33 = ngtcp2_cpymem(v35, (char *)v6 + 294, 0x10u);
  }
  if ( *((_BYTE *)v6 + 293) )
  {
    v36 = (_BYTE *)ngtcp2_put_uvarint(v33, 0xDu);
    v37 = (char *)ngtcp2_put_uvarint(v36, v17);
    if ( *((_BYTE *)v6 + 76) )
    {
      v38 = ngtcp2_cpymem(v37, (char *)v6 + 36, 4u);
      v39 = *((_WORD *)v6 + 17);
    }
    else
    {
      v38 = ngtcp2_cpymem(v37, algn_10066FD91, 4u);
      v39 = 0;
    }
    v40 = (char *)ngtcp2_put_uint16((__int64)v38, v39);
    if ( *((_BYTE *)v6 + 77) )
    {
      v41 = ngtcp2_cpymem(v40, (char *)v6 + 56, 0x10u);
      v42 = *((_WORD *)v6 + 25);
    }
    else
    {
      v41 = ngtcp2_cpymem(v40, algn_10066FD91, 0x10u);
      v42 = 0;
    }
    v43 = (_BYTE *)ngtcp2_put_uint16((__int64)v41, v42);
    *v43 = *(_QWORD *)v6;
    v44 = v43 + 1;
    if ( *(_QWORD *)v6 )
      v44 = ngtcp2_cpymem(v44, (char *)v6 + 8, *(_QWORD *)v6);
    v33 = ngtcp2_cpymem(v44, (char *)v6 + 78, 0x10u);
  }
  if ( *((_BYTE *)v6 + 292) )
    v33 = (char *)sub_100498E14(v33, 16, v6 + 10);
  if ( *((_BYTE *)v6 + 291) )
    v33 = (char *)sub_100498E14(v33, 15, v6 + 8);
  if ( *((_QWORD *)v6 + 24) )
    v33 = (char *)sub_100498E64(v33, 5);
  if ( *((_QWORD *)v6 + 25) )
    v33 = (char *)sub_100498E64(v33, 6);
  if ( *((_QWORD *)v6 + 26) )
    v33 = (char *)sub_100498E64(v33, 7);
  if ( *((_QWORD *)v6 + 27) )
    v33 = (char *)sub_100498E64(v33, 4);
  if ( *((_QWORD *)v6 + 28) )
    v33 = (char *)sub_100498E64(v33, 8);
  if ( *((_QWORD *)v6 + 29) )
    v33 = (char *)sub_100498E64(v33, 9);
  if ( *v51 != 65527 )
    v33 = (char *)sub_100498E64(v33, 3);
  if ( *v52 != 3 )
    v33 = (char *)sub_100498E64(v33, 10);
  if ( *((_BYTE *)v6 + 289) )
  {
    v45 = (_BYTE *)ngtcp2_put_uvarint(v33, 0xCu);
    *v45 = 0;
    v33 = v45 + 1;
  }
  if ( *((_QWORD *)v6 + 34) != 25000000 )
    v33 = (char *)sub_100498E64(v33, 11);
  if ( *((_QWORD *)v6 + 30) )
    v33 = (char *)sub_100498E64(v33, 1);
  if ( (*((_QWORD *)v6 + 32) | 2LL) != 2 )
    v33 = (char *)sub_100498E64(v33, 14);
  if ( *((_QWORD *)v6 + 35) )
    v33 = (char *)sub_100498E64(v33, 32);
  if ( *((_BYTE *)v6 + 310) )
  {
    v46 = (_BYTE *)ngtcp2_put_uvarint(v33, 0x2AB2u);
    *v46 = 0;
    v33 = v46 + 1;
  }
  if ( *((_BYTE *)v6 + 336) )
  {
    v47 = (_BYTE *)ngtcp2_put_uvarint(v33, 0x11u);
    v48 = ngtcp2_put_uvarint(v47, v26);
    v33 = (char *)ngtcp2_put_uint32be(v48, *((_DWORD *)v6 + 78));
    v49 = *((_QWORD *)v6 + 41);
    if ( v49 )
      v33 = ngtcp2_cpymem(v33, *((const void **)v6 + 40), v49);
  }
  if ( v33 - a1 != v13 )
    sub_10052C2E0();
  return v13;
}
