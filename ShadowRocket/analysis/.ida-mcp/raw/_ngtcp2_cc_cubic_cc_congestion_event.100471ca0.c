// _ngtcp2_cc_cubic_cc_congestion_event @ 0x100471ca0
__int64 __fastcall ngtcp2_cc_cubic_cc_congestion_event(
        __int64 result,
        _QWORD *a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5)
{
  unsigned __int64 v5; // x8
  _QWORD *v8; // x19
  unsigned __int64 v9; // x8
  __int128 v10; // q1
  __int128 v11; // q2
  __int128 v12; // q0
  unsigned __int64 v13; // x10
  unsigned __int64 v14; // x9
  unsigned __int64 v15; // x12
  unsigned __int64 v16; // x13
  __int64 v17; // x8
  __int64 v18; // x8
  __int64 v19; // x21
  __int64 v20; // x0
  int v21; // w0
  int v22; // w0
  int v23; // w0
  int v24; // w0
  int v25; // w0
  int v26; // w0
  __int64 v27; // x0
  _BYTE *v28; // x0
  __int64 v29; // x8
  __int64 (__fastcall *v30)(_QWORD, _QWORD, _BYTE *); // x3

  v5 = a2[16];
  if ( v5 == -1 || v5 < a3 )
  {
    v8 = (_QWORD *)result;
    v9 = a2[14];
    if ( *(_QWORD *)(result + 224) < v9 )
    {
      v10 = *(_OWORD *)(result + 80);
      *(_OWORD *)(result + 168) = *(_OWORD *)(result + 96);
      v11 = *(_OWORD *)(result + 128);
      *(_OWORD *)(result + 184) = *(_OWORD *)(result + 112);
      *(_OWORD *)(result + 200) = v11;
      *(_QWORD *)(result + 216) = *(_QWORD *)(result + 144);
      *(_OWORD *)(result + 152) = v10;
      v12 = *((_OWORD *)a2 + 7);
      *(_OWORD *)(result + 224) = v12;
      v9 = v12;
    }
    a2[16] = a5;
    *(_QWORD *)(result + 104) = a5;
    *(_QWORD *)(result + 120) = -1;
    *(_QWORD *)(result + 128) = 0;
    *(_QWORD *)(result + 136) = 0;
    *(_QWORD *)(result + 144) = 0;
    if ( v9 < *(_QWORD *)(result + 88) )
      v13 = 17 * v9 / 0x14;
    else
      v13 = v9;
    v14 = a2[18];
    if ( v13 <= 2 * v14 )
      v13 = 2 * v14;
    *(_QWORD *)(result + 88) = v13;
    v15 = 7 * v9 / 0xA;
    v16 = *(_QWORD *)(*(_QWORD *)(result + 72) + 8LL);
    if ( v9 > 2 * v16 )
    {
      if ( v16 <= *(_QWORD *)(a4 + 8) + a2[17] )
        v16 = *(_QWORD *)(a4 + 8) + a2[17];
      if ( v15 >= v16 )
        v15 = v16;
    }
    *(_QWORD *)(result + 80) = v9;
    if ( v15 <= 2 * v14 )
      v17 = 2 * v14;
    else
      v17 = v15;
    a2[14] = v17;
    a2[15] = v17;
    *(_QWORD *)(result + 112) = v17;
    if ( v15 > v13 )
      sub_100527A38();
    *(_QWORD *)(result + 96) = ngtcp2_cbrt((((5 * (v13 - v17)) & 0x1FFFFFFFFLL) << 29) / v14);
    result = sub_100471B88(a2);
    v18 = *v8;
    if ( (*(_QWORD *)*v8 || *(_QWORD *)(v18 + 8)) && (*(_BYTE *)(v18 + 16) & 0x40) != 0 )
    {
      v19 = ngtcp2_fmt_write_str(*(_QWORD *)(v18 + 96), "I");
      v20 = ngtcp2_log_timestamp(*v8);
      v21 = ngtcp2_fmt_write_uint64w(v19, v20, 8);
      v22 = ngtcp2_fmt_write_str(v21, " 0x");
      v23 = ngtcp2_fmt_write_str(v22, (char *)(*v8 + 48LL));
      v24 = ngtcp2_fmt_write_str(v23, " ");
      v25 = ngtcp2_fmt_write_str(v24, "cca");
      v26 = ngtcp2_fmt_write_str(v25, " ");
      v27 = ngtcp2_fmt_write_str(v26, "reduce cwnd because of packet loss cwnd=");
      v28 = (_BYTE *)ngtcp2_fmt_write_uint64(v27, a2[14]);
      *v28 = 0;
      v29 = *v8;
      v30 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v8;
      if ( v30 )
        return v30(*(_QWORD *)(v29 + 40), *(_QWORD *)(*v8 + 96LL), &v28[-*(_QWORD *)(*v8 + 96LL)]);
      else
        return (*(__int64 (**)(_QWORD, const char *, ...))(v29 + 8))(
                 *(_QWORD *)(v29 + 40),
                 "%s",
                 *(const char **)(*v8 + 96LL));
    }
  }
  return result;
}
