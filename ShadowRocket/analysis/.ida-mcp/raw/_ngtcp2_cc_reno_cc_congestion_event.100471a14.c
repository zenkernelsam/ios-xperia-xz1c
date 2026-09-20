// _ngtcp2_cc_reno_cc_congestion_event @ 0x100471a14
__int64 __fastcall ngtcp2_cc_reno_cc_congestion_event(
        __int64 result,
        _QWORD *a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5)
{
  unsigned __int64 v5; // x8
  _QWORD *v8; // x19
  unsigned __int64 v9; // x8
  __int64 v10; // x8
  __int64 v11; // x21
  __int64 v12; // x0
  int v13; // w0
  int v14; // w0
  int v15; // w0
  int v16; // w0
  int v17; // w0
  int v18; // w0
  __int64 v19; // x0
  _BYTE *v20; // x0
  __int64 v21; // x8
  __int64 (__fastcall *v22)(_QWORD, _QWORD, _BYTE *); // x3

  v5 = a2[16];
  if ( v5 == -1 || v5 < a3 )
  {
    v8 = (_QWORD *)result;
    v9 = a2[14] >> 1;
    if ( v9 <= 2LL * a2[18] )
      v9 = 2LL * a2[18];
    a2[14] = v9;
    a2[15] = v9;
    a2[16] = a5;
    *(_QWORD *)(result + 72) = 0;
    result = sub_100471B88(a2);
    v10 = *v8;
    if ( (*(_QWORD *)*v8 || *(_QWORD *)(v10 + 8)) && (*(_BYTE *)(v10 + 16) & 0x40) != 0 )
    {
      v11 = ngtcp2_fmt_write_str(*(_QWORD *)(v10 + 96), "I");
      v12 = ngtcp2_log_timestamp(*v8);
      v13 = ngtcp2_fmt_write_uint64w(v11, v12, 8);
      v14 = ngtcp2_fmt_write_str(v13, " 0x");
      v15 = ngtcp2_fmt_write_str(v14, (char *)(*v8 + 48LL));
      v16 = ngtcp2_fmt_write_str(v15, " ");
      v17 = ngtcp2_fmt_write_str(v16, "cca");
      v18 = ngtcp2_fmt_write_str(v17, " ");
      v19 = ngtcp2_fmt_write_str(v18, "reduce cwnd because of packet loss cwnd=");
      v20 = (_BYTE *)ngtcp2_fmt_write_uint64(v19, a2[14]);
      *v20 = 0;
      v21 = *v8;
      v22 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v8;
      if ( v22 )
        return v22(*(_QWORD *)(v21 + 40), *(_QWORD *)(*v8 + 96LL), &v20[-*(_QWORD *)(*v8 + 96LL)]);
      else
        return (*(__int64 (**)(_QWORD, const char *, ...))(v21 + 8))(
                 *(_QWORD *)(v21 + 40),
                 "%s",
                 *(const char **)(*v8 + 96LL));
    }
  }
  return result;
}
