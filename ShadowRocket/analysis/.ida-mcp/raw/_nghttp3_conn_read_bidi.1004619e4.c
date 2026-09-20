// _nghttp3_conn_read_bidi @ 0x1004619e4
__int64 __fastcall nghttp3_conn_read_bidi(
        __int64 a1,
        __int64 *a2,
        __int64 a3,
        char *__src,
        __int64 a5,
        int a6,
        __int64 a7)
{
  __int64 v7; // x27
  char *v9; // x25
  __int16 v10; // w8
  __int64 v16; // x28
  char *v17; // x22
  char v18; // w8
  int v19; // w9
  signed __int64 v20; // x27
  int v21; // w0
  __int64 v22; // x8
  unsigned __int64 v23; // x8
  unsigned __int64 v24; // x9
  signed __int64 v25; // x10
  __int64 varint; // x0
  __int64 v27; // x0
  __int64 v28; // x8
  int v29; // w8
  unsigned __int64 v30; // t2
  unsigned __int64 v31; // x8
  signed __int64 v32; // x3
  __int64 v33; // x0
  bool v34; // zf
  int v35; // w8
  int v36; // w9
  unsigned __int64 v37; // t2
  int v38; // w9
  int v39; // w8
  unsigned __int64 v40; // t2
  unsigned int (__fastcall *v41)(__int64, _QWORD, __int64, _QWORD, _QWORD); // x8
  bool v42; // zf
  __int64 v43; // x2
  unsigned int (__fastcall *v44)(__int64, _QWORD, _QWORD, _QWORD); // x8
  int v45; // w8
  unsigned int (__fastcall *v46)(__int64, _QWORD, _QWORD, _QWORD); // x8
  __int64 v48; // x8
  __int64 v49; // x0
  __int64 v50; // x1
  __int64 v51; // x2
  __int64 v52; // x3
  __int64 v53; // x4
  __int64 v54; // [xsp+8h] [xbp-58h]

  v7 = a5;
  if ( __src )
    v9 = &__src[a5];
  else
    v9 = 0;
  v10 = *(_WORD *)(a3 + 640);
  if ( (v10 & 0x200) != 0 )
  {
    *a2 = a5;
    return v7;
  }
  if ( (v10 & 0x10) != 0 )
  {
    *a2 = 0;
    if ( a5 )
      return (int)nghttp3_stream_buffer_data(a3, __src, v9 - __src);
    return v7;
  }
  if ( v9 == __src )
  {
    v7 = 0;
    v17 = __src;
    if ( a6 )
    {
LABEL_117:
      v45 = *(_DWORD *)(a3 + 584);
      if ( v45 != 5 )
      {
        if ( v45 )
          return -602;
        if ( *(_QWORD *)(a3 + 520) )
          return -606;
        v21 = nghttp3_stream_transit_rx_http_state(a3, 4);
        if ( v21 )
          return v21;
        v46 = *(unsigned int (__fastcall **)(__int64, _QWORD, _QWORD, _QWORD))(a1 + 216);
        if ( v46 && v46(a1, *(_QWORD *)(a3 + 32), *(_QWORD *)(a1 + 2096), *(_QWORD *)(a3 + 456)) )
          return -902;
      }
    }
LABEL_126:
    v48 = v17 - __src;
LABEL_127:
    *a2 = v48;
    return v7;
  }
  v54 = v9 - __src;
  v16 = 0;
  v17 = __src;
  while ( 1 )
  {
    v18 = 0;
    v19 = *(_DWORD *)(a3 + 584);
    if ( v19 > 2 )
      break;
    if ( v19 )
    {
      if ( v19 != 1 )
      {
        if ( v19 != 2 )
          goto LABEL_96;
        if ( *(_QWORD *)(a3 + 576) >= (unsigned __int64)(v9 - v17) )
          v20 = v9 - v17;
        else
          v20 = *(_QWORD *)(a3 + 576);
        v21 = nghttp3_conn_on_data(a1, a3, v17, v20);
        if ( v21 )
          return v21;
        v17 += v20;
        v22 = *(_QWORD *)(a3 + 576) - v20;
        *(_QWORD *)(a3 + 576) = v22;
        if ( v22 )
          goto LABEL_116;
        if ( (unsigned int)nghttp3_stream_transit_rx_http_state(a3, 1) )
          sub_100525E90();
        goto LABEL_95;
      }
    }
    else
    {
      if ( v9 - v17 <= 0 )
        sub_100525F30();
      varint = nghttp3_read_varint((int)a3 + 512, v17);
      if ( varint < 0 )
        return -606;
      v17 += varint;
      v16 += varint;
      if ( *(_QWORD *)(a3 + 520) )
        goto LABEL_116;
      *(_QWORD *)(a3 + 544) = *(_QWORD *)(a3 + 512);
      nghttp3_varint_read_state_reset(a3 + 512);
      *(_DWORD *)(a3 + 584) = 1;
      if ( v17 == v9 )
        goto LABEL_115;
    }
    if ( v9 - v17 <= 0 )
      sub_100525F08();
    v27 = nghttp3_read_varint((int)a3 + 512, v17);
    if ( v27 < 0 )
      return -602;
    v17 += v27;
    v16 += v27;
    if ( *(_QWORD *)(a3 + 520) )
      goto LABEL_116;
    *(_QWORD *)(a3 + 576) = *(_QWORD *)(a3 + 512);
    nghttp3_varint_read_state_reset(a3 + 512);
    v28 = *(_QWORD *)(a3 + 544);
    if ( v28 >= 1 )
    {
      if ( v28 > 1 )
      {
        v7 = -601;
        if ( (unsigned __int64)(v28 - 2) < 8 || (unsigned __int64)(v28 - 984832) < 2 || v28 == 13 )
          return v7;
LABEL_64:
        if ( a7 != -1 && (unsigned int)nghttp3_ratelim_drain(a1 + 1728, 1, a7) )
          return -610;
        *(_DWORD *)(a3 + 584) = 4;
        v18 = 1;
        goto LABEL_96;
      }
      v21 = nghttp3_stream_transit_rx_http_state(a3, 2);
      if ( v21 )
        return v21;
      if ( !*(_QWORD *)(a3 + 576) )
      {
        v21 = nghttp3_stream_empty_headers_allowed(a3);
        if ( v21 )
          return v21;
        if ( (unsigned int)nghttp3_stream_transit_rx_http_state(a3, 3) )
          sub_100525EB8();
        goto LABEL_95;
      }
      HIDWORD(v30) = *(_DWORD *)(a3 + 600) - 2;
      LODWORD(v30) = HIDWORD(v30);
      v29 = v30 >> 2;
      if ( v29 > 1 )
      {
        if ( v29 == 3 )
          goto LABEL_103;
        if ( v29 != 2 )
          goto LABEL_140;
      }
      else if ( v29 )
      {
        if ( v29 != 1 )
          goto LABEL_140;
LABEL_103:
        v44 = *(unsigned int (__fastcall **)(__int64, _QWORD, _QWORD, _QWORD))(a1 + 184);
        if ( v44 )
        {
LABEL_104:
          if ( v44(a1, *(_QWORD *)(a3 + 32), *(_QWORD *)(a1 + 2096), *(_QWORD *)(a3 + 456)) )
            return -902;
        }
LABEL_105:
        v18 = 0;
        v38 = 3;
        goto LABEL_106;
      }
      v44 = *(unsigned int (__fastcall **)(__int64, _QWORD, _QWORD, _QWORD))(a1 + 160);
      if ( v44 )
        goto LABEL_104;
      goto LABEL_105;
    }
    if ( v28 )
      goto LABEL_64;
    v21 = nghttp3_stream_transit_rx_http_state(a3, 0);
    if ( v21 )
      return v21;
    if ( !*(_QWORD *)(a3 + 576) )
    {
      if ( (unsigned int)nghttp3_stream_transit_rx_http_state(a3, 1) )
        sub_100525EE0();
LABEL_95:
      nghttp3_stream_read_state_reset(a3 + 512);
      v18 = 0;
      goto LABEL_96;
    }
    v18 = 0;
    v38 = 2;
LABEL_106:
    *(_DWORD *)(a3 + 584) = v38;
LABEL_96:
    if ( v17 == v9 && (v18 & 1) == 0 )
    {
LABEL_115:
      v17 = v9;
LABEL_116:
      v7 = v16;
      if ( !a6 )
        goto LABEL_126;
      goto LABEL_117;
    }
  }
  if ( v19 != 3 )
  {
    if ( v19 != 4 )
    {
      if ( v19 == 5 )
      {
        v7 = v9 - v17 + v16;
        v48 = v54;
        goto LABEL_127;
      }
      goto LABEL_96;
    }
    v23 = *(_QWORD *)(a3 + 576);
    v24 = v9 - v17;
    if ( v23 >= v9 - v17 )
      v25 = v9 - v17;
    else
      v25 = *(_QWORD *)(a3 + 576);
    v17 += v25;
    v16 += v25;
    *(_QWORD *)(a3 + 576) = v23 - v25;
    if ( v23 > v24 )
      goto LABEL_116;
    goto LABEL_95;
  }
  v31 = *(_QWORD *)(a3 + 576);
  if ( v31 >= v9 - v17 )
    v32 = v9 - v17;
  else
    v32 = *(_QWORD *)(a3 + 576);
  v33 = nghttp3_conn_on_headers(a1, a3, v17, v32, v31 <= v9 - v17);
  v7 = v33;
  if ( v33 < 0 )
    return v7;
  v17 += v33;
  v16 += v33;
  v34 = *(_QWORD *)(a3 + 576) == v33;
  *(_QWORD *)(a3 + 576) -= v33;
  if ( (*(_WORD *)(a3 + 640) & 0x10) == 0 )
  {
    if ( !v34 )
      goto LABEL_116;
    v35 = *(_DWORD *)(a3 + 600) - 2;
    HIDWORD(v37) = v35;
    LODWORD(v37) = v35;
    v36 = v37 >> 2;
    if ( v36 <= 1 )
    {
      if ( v36 )
      {
        if ( v36 != 1 )
          goto LABEL_138;
        goto LABEL_74;
      }
      v21 = nghttp3_http_on_request_headers(a3 + 608);
LABEL_72:
      if ( v21 )
        return v21;
      v35 = *(_DWORD *)(a3 + 600) - 2;
      goto LABEL_74;
    }
    if ( v36 == 2 )
    {
      v21 = nghttp3_http_on_response_headers(a3 + 608);
      goto LABEL_72;
    }
    if ( v36 != 3 )
    {
LABEL_138:
      nghttp3_unreachable_fail("nghttp3_conn.c", 1724, "nghttp3_conn_read_bidi");
LABEL_139:
      nghttp3_unreachable_fail("nghttp3_conn.c", 1753, "nghttp3_conn_read_bidi");
LABEL_140:
      v49 = nghttp3_unreachable_fail("nghttp3_conn.c", 1633, "nghttp3_conn_read_bidi");
      return sub_100461FD0(v49, v50, v51, v52, v53);
    }
LABEL_74:
    HIDWORD(v40) = v35;
    LODWORD(v40) = v35;
    v39 = v40 >> 2;
    if ( v39 > 1 )
    {
      if ( v39 == 2 )
        goto LABEL_86;
      if ( v39 != 3 )
        goto LABEL_139;
LABEL_80:
      v41 = *(unsigned int (__fastcall **)(__int64, _QWORD, __int64, _QWORD, _QWORD))(a1 + 200);
      if ( v41 )
      {
LABEL_87:
        if ( a6 )
          v42 = v17 == v9;
        else
          v42 = 0;
        v43 = v42;
        if ( v41(a1, *(_QWORD *)(a3 + 32), v43, *(_QWORD *)(a1 + 2096), *(_QWORD *)(a3 + 456)) )
          return -902;
      }
    }
    else
    {
      if ( v39 )
      {
        if ( v39 != 1 )
          goto LABEL_139;
        goto LABEL_80;
      }
      if ( *(_DWORD *)(a1 + 2104) )
      {
        if ( (*(_BYTE *)(a3 + 637) & 0x80) != 0 && (*(_WORD *)(a3 + 640) & 0xC00) == 0 )
        {
          v21 = sub_100463388(a1, a3, a3 + 624);
          if ( v21 )
            return v21;
        }
      }
LABEL_86:
      v41 = *(unsigned int (__fastcall **)(__int64, _QWORD, __int64, _QWORD, _QWORD))(a1 + 176);
      if ( v41 )
        goto LABEL_87;
    }
    if ( (unsigned int)nghttp3_stream_transit_rx_http_state(a3, 3) )
      sub_100525E68();
    goto LABEL_95;
  }
  if ( v17 == v9
    || nghttp3_stream_get_buffered_datalen(a3)
    || (v21 = nghttp3_stream_buffer_data(a3, v17, v9 - v17)) == 0 )
  {
    *a2 = v17 - __src;
    return v16;
  }
  return v21;
}
