// _nghttp3_conn_read_uni @ 0x100461724
__int64 __fastcall nghttp3_conn_read_uni(__int64 a1, __int64 a2, char *__src, __int64 a4, int a5, __int64 a6)
{
  __int64 v8; // x19
  char *v9; // x23
  __int64 v12; // x24
  __int64 v13; // x8
  __int64 qpack_encoder; // x0
  __int64 *v15; // x26
  __int64 varint; // x0
  __int64 v17; // x27
  __int64 v18; // x8
  __int16 v20; // w8
  __int64 v21; // x8
  __int16 v22; // w8
  __int16 v23; // w8
  unsigned int (__fastcall *v24)(__int64, _QWORD, __int64, _QWORD, _QWORD); // x8
  int v25; // w0
  int v26; // w1
  int v27; // w2
  void *v28; // x3

  v8 = a4;
  v9 = __src;
  if ( !a4 && !a5 )
    sub_100525DF0();
  if ( (*(_WORD *)(a2 + 640) & 1) != 0 )
  {
    v12 = 0;
    goto LABEL_11;
  }
  if ( !a4 && a5 )
  {
    if ( !*(_QWORD *)(a2 + 520) )
    {
      if ( a6 == -1 || !(unsigned int)nghttp3_ratelim_drain(a1 + 1728, 1, a6) )
        return (int)sub_100461FD0(a1, a2, 0, 0, 0);
      return -610;
    }
    return -606;
  }
  if ( !a4 )
    sub_100525E40();
  v15 = (__int64 *)(a2 + 512);
  varint = nghttp3_read_varint((int)a2 + 512, __src);
  if ( varint < 0 )
    return -606;
  v12 = varint;
  if ( *(_QWORD *)(a2 + 520) )
  {
    if ( (*(_WORD *)(a2 + 640) & 1) == 0 )
    {
      if ( v8 != varint )
        sub_100525E18();
      return v8;
    }
    goto LABEL_51;
  }
  v17 = *v15;
  nghttp3_varint_read_state_reset(a2 + 512);
  if ( v17 > 1 )
  {
    if ( v17 == 2 )
    {
      v23 = *(_WORD *)(a1 + 2108);
      if ( (v23 & 4) == 0 )
      {
        *(_WORD *)(a1 + 2108) = v23 | 4;
        v21 = 2;
        goto LABEL_49;
      }
    }
    else
    {
      if ( v17 != 3 )
      {
LABEL_44:
        v21 = -1;
        goto LABEL_49;
      }
      v20 = *(_WORD *)(a1 + 2108);
      if ( (v20 & 8) == 0 )
      {
        *(_WORD *)(a1 + 2108) = v20 | 8;
        v21 = 3;
LABEL_49:
        *(_QWORD *)(a2 + 504) = v21;
        goto LABEL_50;
      }
    }
    return -609;
  }
  if ( v17 )
  {
    if ( v17 != 1 )
      goto LABEL_44;
    return -609;
  }
  v22 = *(_WORD *)(a1 + 2108);
  if ( (v22 & 2) != 0 )
    return -609;
  *(_WORD *)(a1 + 2108) = v22 | 2;
  *(_QWORD *)(a2 + 504) = 0;
  *(_DWORD *)(a2 + 584) = 0;
LABEL_50:
  *(_WORD *)(a2 + 640) |= 1u;
LABEL_51:
  if ( *(_QWORD *)(a2 + 504) == -1 )
  {
    if ( a6 != -1 && (unsigned int)nghttp3_ratelim_drain(a1 + 1728, 1, a6) )
      return -610;
    if ( !a5 )
    {
      v24 = *(unsigned int (__fastcall **)(__int64, _QWORD, __int64, _QWORD, _QWORD))(a1 + 208);
      if ( v24 )
      {
        if ( v24(a1, *(_QWORD *)(a2 + 32), 259, *(_QWORD *)(a1 + 2096), *(_QWORD *)(a2 + 456)) )
          return -902;
      }
    }
  }
  v8 -= v12;
  if ( !v8 )
    return v12;
  v9 += v12;
LABEL_11:
  v13 = *(_QWORD *)(a2 + 504);
  if ( v13 > 1 )
  {
    if ( v13 == 2 )
    {
      if ( !a5 )
      {
        qpack_encoder = nghttp3_conn_read_qpack_encoder(a1, v9, v8, a6);
        goto LABEL_34;
      }
      return -605;
    }
    if ( v13 == 3 )
    {
      if ( !a5 )
      {
        qpack_encoder = nghttp3_qpack_encoder_read_decoder(a1 + 656, v9, v8);
        goto LABEL_34;
      }
      return -605;
    }
  }
  else
  {
    if ( v13 == -1 )
    {
LABEL_35:
      if ( v8 >= 0 )
        v18 = v12;
      else
        v18 = 0;
      v8 += v18;
      return v8;
    }
    if ( !v13 )
    {
      if ( !a5 )
      {
        qpack_encoder = nghttp3_conn_read_control(a1, a2, v9);
LABEL_34:
        v8 = qpack_encoder;
        goto LABEL_35;
      }
      return -605;
    }
  }
  v25 = nghttp3_unreachable_fail("nghttp3_conn.c", 712, "nghttp3_conn_read_uni");
  return nghttp3_conn_read_bidi(v25, v26, v27, v28);
}
