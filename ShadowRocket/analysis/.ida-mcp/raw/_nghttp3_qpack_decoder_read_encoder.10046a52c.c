// _nghttp3_qpack_decoder_read_encoder @ 0x10046a52c
__int64 __fastcall nghttp3_qpack_decoder_read_encoder(__int64 a1, _BYTE *a2, __int64 a3)
{
  __int64 v3; // x20
  __int64 v6; // x22
  unsigned __int64 v7; // x8
  _BYTE *v9; // x23
  _BYTE *v10; // x24
  unsigned int v11; // w8
  int v12; // w9
  __int64 v13; // x0
  __int64 v14; // x25
  _BYTE *v15; // x0
  __int64 v16; // x8
  int v17; // w8
  __int64 v18; // x0
  __int64 v19; // x0
  unsigned __int64 v20; // x8
  unsigned __int64 v21; // x25
  unsigned __int64 v22; // x1
  __int64 v23; // x9
  _BYTE *v24; // x0
  __int64 v25; // x8
  __int64 v26; // x0
  __int64 v27; // x0
  unsigned __int64 v28; // x8
  unsigned int v29; // w25
  unsigned __int64 v30; // x1
  __int64 v31; // x0
  int v32; // w8
  int v33; // w0
  __int64 v34; // x0
  int v35; // [xsp+Ch] [xbp-54h] BYREF

  if ( *(_BYTE *)(a1 + 104) )
    return -108;
  v3 = a3;
  if ( !a3 )
    return v3;
  v6 = *(_QWORD *)(a1 + 48);
  v7 = *(_QWORD *)(a1 + 304) + a3;
  *(_QWORD *)(a1 + 304) = v7;
  if ( v7 > 0x20000 )
    return -402;
  v9 = &a2[a3];
  v10 = a2;
  while ( 1 )
  {
    LOBYTE(v11) = 0;
    v12 = *(_DWORD *)(a1 + 112);
    if ( v12 > 4 )
      break;
    if ( v12 > 1 )
    {
      if ( v12 == 2 )
      {
        *(_DWORD *)(a1 + 248) = ((unsigned __int8)*v10 >> *(_DWORD *)(a1 + 216)) & 1;
        *(_DWORD *)(a1 + 112) = 3;
        *(_QWORD *)(a1 + 208) = 0;
        *(_QWORD *)(a1 + 224) = 0;
      }
      else if ( v12 != 3 )
      {
        v13 = sub_10046ACCC(a1 + 120, a1 + 128, v10, v9);
        if ( v13 < 0 )
        {
          if ( v13 != -108 )
            sub_100526EF8();
LABEL_100:
          v33 = -402;
          goto LABEL_101;
        }
        v10 += v13;
        if ( *(_QWORD *)(a1 + 208) )
          return v10 - a2;
        **(_BYTE **)(a1 + 152) = 0;
        goto LABEL_51;
      }
      v27 = sub_10046A360(&v35, a1 + 120, v10, v9);
      if ( v27 < 0 )
      {
        if ( v27 != -108 )
          sub_100526F20();
        goto LABEL_100;
      }
      v10 += v27;
      if ( !v35 )
        return v10 - a2;
      v28 = *(_QWORD *)(a1 + 208);
      if ( v28 > 0x100 )
      {
LABEL_89:
        v33 = -109;
LABEL_101:
        *(_BYTE *)(a1 + 104) = 1;
        return v33;
      }
      if ( *(_DWORD *)(a1 + 248) )
      {
        if ( v28 > 0xA0 )
          goto LABEL_89;
        v29 = (209720 * (v28 & 0x1FFF)) >> 17;
        *(_DWORD *)(a1 + 112) = 4;
        nghttp3_qpack_huffman_decode_context_init(a1 + 120);
        v30 = v29 + 1;
      }
      else
      {
        *(_DWORD *)(a1 + 112) = 5;
        v30 = v28 + 1;
      }
      v33 = nghttp3_rcbuf_new(a1 + 192, v30, v6);
      if ( v33 )
        goto LABEL_101;
      nghttp3_buf_wrap_init(
        (_QWORD *)(a1 + 128),
        *(_QWORD *)(*(_QWORD *)(a1 + 192) + 8LL),
        *(_QWORD *)(*(_QWORD *)(a1 + 192) + 16LL));
      goto LABEL_73;
    }
    if ( !v12 )
    {
      v11 = (unsigned __int8)*v10 >> 5;
      if ( v11 > 3 )
      {
        LOBYTE(v11) = 0;
        *(_DWORD *)(a1 + 116) = 0;
        *(_DWORD *)(a1 + 244) = (*v10 & 0x40) == 0;
        *(_QWORD *)(a1 + 216) = 6;
        *(_DWORD *)(a1 + 112) = 1;
      }
      else
      {
        if ( v11 - 2 >= 2 )
        {
          if ( v11 )
          {
            LOBYTE(v11) = 0;
            *(_QWORD *)(a1 + 216) = 5;
            v23 = 0x300000001LL;
          }
          else
          {
            *(_DWORD *)(a1 + 244) = 1;
            *(_QWORD *)(a1 + 216) = 5;
            v23 = 0x200000001LL;
          }
        }
        else
        {
          LOBYTE(v11) = 0;
          *(_DWORD *)(a1 + 244) = 0;
          *(_QWORD *)(a1 + 216) = 5;
          v23 = 0x100000002LL;
        }
        *(_QWORD *)(a1 + 112) = v23;
      }
      goto LABEL_85;
    }
    if ( v12 == 1 )
    {
      v18 = sub_10046A360(&v35, a1 + 120, v10, v9);
      if ( v18 < 0 )
      {
        if ( v18 != -108 )
          sub_100526F48();
        goto LABEL_100;
      }
      v10 += v18;
      if ( !v35 )
        return v10 - a2;
      if ( *(_DWORD *)(a1 + 116) == 3 )
      {
        if ( (unsigned int)nghttp3_qpack_decoder_set_max_dtable_capacity(a1) )
          goto LABEL_100;
LABEL_66:
        *(_DWORD *)(a1 + 112) = 0;
        *(_QWORD *)(a1 + 192) = 0;
        *(_QWORD *)(a1 + 200) = 0;
        nghttp3_buf_init((_OWORD *)(a1 + 128));
        nghttp3_buf_init((_OWORD *)(a1 + 160));
        LOBYTE(v11) = 0;
        *(_OWORD *)(a1 + 236) = 0u;
        *(_OWORD *)(a1 + 208) = 0u;
        *(_OWORD *)(a1 + 224) = 0u;
        goto LABEL_85;
      }
      v33 = nghttp3_qpack_decoder_rel2abs(a1, a1 + 120);
      if ( v33 < 0 )
        goto LABEL_101;
      v11 = *(_DWORD *)(a1 + 116);
      if ( v11 )
      {
        if ( v11 != 2 )
          goto LABEL_104;
        v33 = nghttp3_qpack_decoder_dtable_duplicate_add(a1);
        if ( v33 )
          goto LABEL_101;
        *(_DWORD *)(a1 + 112) = 0;
        nghttp3_qpack_read_state_reset(a1 + 120);
LABEL_73:
        LOBYTE(v11) = 0;
        goto LABEL_85;
      }
      *(_QWORD *)(a1 + 216) = 7;
      *(_DWORD *)(a1 + 112) = 6;
    }
LABEL_85:
    if ( v10 == v9 && (v11 & 1) == 0 )
      return v3;
  }
  if ( v12 <= 6 )
  {
    if ( v12 == 5 )
    {
      if ( (unsigned __int64)(v9 - v10) >= *(_QWORD *)(a1 + 208) )
        v14 = *(_QWORD *)(a1 + 208);
      else
        v14 = v9 - v10;
      v24 = (_BYTE *)nghttp3_cpymem(*(_QWORD *)(a1 + 152), v10, v14);
      *(_QWORD *)(a1 + 152) = v24;
      v25 = *(_QWORD *)(a1 + 208);
      *(_QWORD *)(a1 + 208) = v25 - v14;
      if ( v14 < 0 )
      {
LABEL_90:
        v33 = v14;
        goto LABEL_101;
      }
      v10 += v14;
      if ( v25 != v14 )
        return v10 - a2;
      *v24 = 0;
LABEL_51:
      v26 = nghttp3_buf_len(a1 + 128);
      LOBYTE(v11) = 0;
      *(_QWORD *)(*(_QWORD *)(a1 + 192) + 16LL) = v26;
      *(_DWORD *)(a1 + 112) = 6;
      *(_QWORD *)(a1 + 216) = 7;
      goto LABEL_85;
    }
    *(_DWORD *)(a1 + 248) = ((unsigned __int8)*v10 >> *(_DWORD *)(a1 + 216)) & 1;
    *(_DWORD *)(a1 + 112) = 7;
    *(_QWORD *)(a1 + 208) = 0;
    *(_QWORD *)(a1 + 224) = 0;
    goto LABEL_36;
  }
  if ( v12 == 7 )
  {
LABEL_36:
    v19 = sub_10046A360(&v35, a1 + 120, v10, v9);
    if ( v19 < 0 )
    {
      if ( v19 != -108 )
        sub_100526ED0();
      goto LABEL_100;
    }
    v10 += v19;
    if ( !v35 )
      return v10 - a2;
    v20 = *(_QWORD *)(a1 + 208);
    if ( v20 > 0x10000 )
      goto LABEL_89;
    if ( *(_DWORD *)(a1 + 248) )
    {
      if ( v20 > 0xA000 )
        goto LABEL_89;
      v21 = (1717986919 * (unsigned __int64)(unsigned int)(8 * v20)) >> 33;
      *(_DWORD *)(a1 + 112) = 8;
      nghttp3_qpack_huffman_decode_context_init(a1 + 120);
      v22 = (unsigned int)(v21 + 1);
    }
    else
    {
      *(_DWORD *)(a1 + 112) = 9;
      v22 = v20 + 1;
    }
    v33 = nghttp3_rcbuf_new(a1 + 200, v22, v6);
    if ( v33 )
      goto LABEL_101;
    nghttp3_buf_wrap_init(
      (_QWORD *)(a1 + 160),
      *(_QWORD *)(*(_QWORD *)(a1 + 200) + 8LL),
      *(_QWORD *)(*(_QWORD *)(a1 + 200) + 16LL));
    LOBYTE(v11) = 1;
    goto LABEL_85;
  }
  if ( v12 == 8 )
  {
    v31 = sub_10046ACCC(a1 + 120, a1 + 160, v10, v9);
    if ( v31 < 0 )
    {
      if ( v31 != -108 )
        sub_100526EA8();
      goto LABEL_100;
    }
    v10 += v31;
    if ( *(_QWORD *)(a1 + 208) )
      return v10 - a2;
    **(_BYTE **)(a1 + 184) = 0;
    *(_QWORD *)(*(_QWORD *)(a1 + 200) + 16LL) = nghttp3_buf_len(a1 + 160);
    v32 = *(_DWORD *)(a1 + 116);
    if ( v32 != 1 )
    {
      if ( v32 )
        goto LABEL_103;
      goto LABEL_63;
    }
LABEL_64:
    v33 = nghttp3_qpack_decoder_dtable_literal_add(a1);
LABEL_65:
    if ( v33 )
      goto LABEL_101;
    goto LABEL_66;
  }
  if ( v12 != 9 )
    goto LABEL_85;
  if ( (unsigned __int64)(v9 - v10) >= *(_QWORD *)(a1 + 208) )
    v14 = *(_QWORD *)(a1 + 208);
  else
    v14 = v9 - v10;
  v15 = (_BYTE *)nghttp3_cpymem(*(_QWORD *)(a1 + 184), v10, v14);
  *(_QWORD *)(a1 + 184) = v15;
  v16 = *(_QWORD *)(a1 + 208);
  *(_QWORD *)(a1 + 208) = v16 - v14;
  if ( v14 < 0 )
    goto LABEL_90;
  v10 += v14;
  if ( v16 != v14 )
    return v10 - a2;
  *v15 = 0;
  *(_QWORD *)(*(_QWORD *)(a1 + 200) + 16LL) = nghttp3_buf_len(a1 + 160);
  v17 = *(_DWORD *)(a1 + 116);
  if ( v17 == 1 )
    goto LABEL_64;
  if ( !v17 )
  {
LABEL_63:
    v33 = nghttp3_qpack_decoder_dtable_indexed_add(a1);
    goto LABEL_65;
  }
  nghttp3_unreachable_fail("nghttp3_qpack.c", 3134, "nghttp3_qpack_decoder_read_encoder");
LABEL_103:
  nghttp3_unreachable_fail("nghttp3_qpack.c", 3101, "nghttp3_qpack_decoder_read_encoder");
LABEL_104:
  v34 = nghttp3_unreachable_fail("nghttp3_qpack.c", 2932, "nghttp3_qpack_decoder_read_encoder");
  return nghttp3_qpack_decoder_set_max_dtable_capacity(v34);
}
