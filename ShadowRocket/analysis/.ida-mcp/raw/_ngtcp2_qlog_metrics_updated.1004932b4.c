// _ngtcp2_qlog_metrics_updated @ 0x1004932b4
_QWORD *__fastcall ngtcp2_qlog_metrics_updated(_QWORD *result, unsigned __int64 *a2)
{
  _QWORD *v3; // x19
  __int64 v4; // x0
  _BYTE *v5; // x0
  unsigned __int64 v6; // x22
  _WORD *v7; // x0
  _BYTE *v8; // x0
  unsigned __int64 v9; // x24
  _WORD *v10; // x0
  _BYTE *v11; // x0
  unsigned __int64 v12; // x25
  _WORD *v13; // x0
  _BYTE *v14; // x0
  unsigned __int64 v15; // x25
  _WORD *v16; // x0
  _BYTE *v17; // x0
  unsigned __int64 v18; // x21
  _WORD *v19; // x0
  _BYTE *v20; // x0
  unsigned __int64 v21; // x21
  _WORD *v22; // x0
  _BYTE *v23; // x0
  unsigned __int64 v24; // x21
  _WORD *v25; // x0
  _BYTE *v26; // x0
  unsigned __int64 v27; // x20
  _WORD *v28; // x0
  __int64 v29; // x0
  _WORD v30[512]; // [xsp+8h] [xbp-448h] BYREF

  if ( *result )
  {
    v3 = result;
    v30[0] = 31518;
    v4 = sub_100493200();
    v5 = (_BYTE *)ngtcp2_cpymem(v4, ",\"name\":\"recovery:metrics_updated\",\"data\":{", 43);
    v6 = a2[1];
    if ( v6 != -1 )
    {
      *v5 = 34;
      v7 = (_WORD *)ngtcp2_cpymem(v5 + 1, "min_rtt", 7);
      *v7 = 14882;
      v8 = (_BYTE *)ngtcp2_encode_uint(v7 + 1, v6 / 0xF4240);
      *v8 = 44;
      v5 = v8 + 1;
    }
    v9 = a2[2];
    *v5 = 34;
    v10 = (_WORD *)ngtcp2_cpymem(v5 + 1, "smoothed_rtt", 12);
    *v10 = 14882;
    v11 = (_BYTE *)ngtcp2_encode_uint(v10 + 1, v9 / 0xF4240);
    *v11 = 44;
    v12 = *a2;
    v11[1] = 34;
    v13 = (_WORD *)ngtcp2_cpymem(v11 + 2, "latest_rtt", 10);
    *v13 = 14882;
    v14 = (_BYTE *)ngtcp2_encode_uint(v13 + 1, v12 / 0xF4240);
    *v14 = 44;
    v15 = a2[3];
    v14[1] = 34;
    v16 = (_WORD *)ngtcp2_cpymem(v14 + 2, "rtt_variance", 12);
    *v16 = 14882;
    v17 = (_BYTE *)ngtcp2_encode_uint(v16 + 1, v15 / 0xF4240);
    *v17 = 44;
    v18 = a2[6];
    v17[1] = 34;
    v19 = (_WORD *)ngtcp2_cpymem(v17 + 2, "pto_count", 9);
    *v19 = 14882;
    v20 = (_BYTE *)ngtcp2_encode_uint(v19 + 1, v18);
    *v20 = 44;
    v21 = a2[14];
    v20[1] = 34;
    v22 = (_WORD *)ngtcp2_cpymem(v20 + 2, "congestion_window", 17);
    *v22 = 14882;
    v23 = (_BYTE *)ngtcp2_encode_uint(v22 + 1, v21);
    *v23 = 44;
    v24 = a2[17];
    v23[1] = 34;
    v25 = (_WORD *)ngtcp2_cpymem(v23 + 2, "bytes_in_flight", 15);
    *v25 = 14882;
    v26 = (_BYTE *)ngtcp2_encode_uint(v25 + 1, v24);
    if ( a2[15] != -1 )
    {
      *v26 = 44;
      v27 = a2[15];
      v26[1] = 34;
      v28 = (_WORD *)ngtcp2_cpymem(v26 + 2, "ssthresh", 8);
      *v28 = 14882;
      v26 = (_BYTE *)ngtcp2_encode_uint(v28 + 1, v27);
    }
    v29 = ngtcp2_cpymem(v26, "}}\n", 3);
    return (_QWORD *)((__int64 (__fastcall *)(_QWORD, _QWORD, _WORD *, __int64))*v3)(v3[7], 0, v30, v29 - (_QWORD)v30);
  }
  return result;
}
