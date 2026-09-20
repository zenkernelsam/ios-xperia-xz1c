// _nghttp3_qpack_encoder_read_decoder @ 0x10046a178
__int64 __fastcall nghttp3_qpack_encoder_read_decoder(__int64 a1, unsigned __int8 *a2, __int64 a3)
{
  __int64 v3; // x19
  unsigned __int64 v6; // x8
  unsigned __int8 *v8; // x22
  unsigned __int64 *v9; // x24
  _QWORD *v10; // x25
  unsigned __int8 *v11; // x23
  int v12; // w8
  unsigned __int64 v13; // x8
  int v14; // w9
  __int64 v15; // x8
  __int64 v16; // x0
  int v17; // w8
  unsigned __int64 v18; // x8
  __int64 v19; // x9
  int v20; // w0
  __int64 v21; // x0
  __int64 v22; // x1
  __int64 v23; // x2
  __int64 v24; // x3
  int v25; // [xsp+Ch] [xbp-54h] BYREF

  if ( *(_BYTE *)(a1 + 104) )
    return -108;
  v3 = a3;
  if ( !a3 )
    return v3;
  v6 = *(_QWORD *)(a1 + 1016) + a3;
  *(_QWORD *)(a1 + 1016) = v6;
  if ( v6 > 0x1000 )
    return -403;
  v8 = &a2[a3];
  v9 = (unsigned __int64 *)(a1 + 952);
  v10 = (_QWORD *)(a1 + 936);
  v11 = a2;
  while ( 1 )
  {
    v12 = *(_DWORD *)(a1 + 856);
    if ( v12 == 1 )
      goto LABEL_11;
    if ( v12 )
      break;
    v13 = (unsigned __int64)*v11 >> 6;
    v14 = dword_10066AF90[v13];
    v15 = qword_10066AF58[v13];
    *(_DWORD *)(a1 + 860) = v14;
    *(_QWORD *)(a1 + 960) = v15;
    *(_DWORD *)(a1 + 856) = 1;
LABEL_11:
    v16 = sub_10046A360(&v25, a1 + 864, v11, v8);
    if ( v16 < 0 )
    {
      if ( v16 != -108 )
        sub_100526E80();
      v3 = -403;
      goto LABEL_29;
    }
    v11 += v16;
    if ( !v25 )
      return v11 - a2;
    v17 = *(_DWORD *)(a1 + 860);
    if ( v17 == 2 )
    {
      nghttp3_qpack_encoder_cancel_stream((_QWORD *)a1, *(_QWORD *)(a1 + 952));
    }
    else if ( v17 == 1 )
    {
      v20 = nghttp3_qpack_encoder_ack_header((_QWORD *)a1, *(_QWORD *)(a1 + 952));
      if ( v20 )
        goto LABEL_28;
    }
    else
    {
      if ( v17 )
        goto LABEL_32;
      v18 = *v9;
      if ( !*v9 || (v19 = *(_QWORD *)(a1 + 848), *(_QWORD *)(a1 + 96) - v19 < v18) )
      {
        v20 = -403;
LABEL_28:
        v3 = v20;
LABEL_29:
        *(_BYTE *)(a1 + 104) = 1;
        return v3;
      }
      *(_QWORD *)(a1 + 848) = v19 + v18;
      nghttp3_qpack_encoder_unblock(a1, v19 + v18);
    }
    *(_DWORD *)(a1 + 856) = 0;
    *v10 = 0;
    *(_QWORD *)(a1 + 944) = 0;
    nghttp3_buf_init((_OWORD *)(a1 + 872));
    nghttp3_buf_init((_OWORD *)(a1 + 904));
    *(_OWORD *)(a1 + 980) = 0u;
    *(_OWORD *)v9 = 0u;
    *(_OWORD *)(a1 + 968) = 0u;
    if ( v11 == v8 )
      return v3;
  }
  nghttp3_unreachable_fail("nghttp3_qpack.c", 2632, "nghttp3_qpack_encoder_read_decoder");
LABEL_32:
  v21 = nghttp3_unreachable_fail("nghttp3_qpack.c", 2625, "nghttp3_qpack_encoder_read_decoder");
  return sub_10046A360(v21, v22, v23, v24);
}
