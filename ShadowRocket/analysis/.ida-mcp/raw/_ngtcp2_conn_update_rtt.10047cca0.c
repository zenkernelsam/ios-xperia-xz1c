// _ngtcp2_conn_update_rtt @ 0x10047cca0
__int64 __fastcall ngtcp2_conn_update_rtt(__int64 result, unsigned __int64 a2, unsigned __int64 a3, __int64 a4)
{
  unsigned __int64 v4; // x20
  __int64 v6; // x19
  unsigned __int64 v7; // x8
  __int64 v8; // x22
  __int64 v9; // x0
  int v10; // w0
  int v11; // w0
  int v12; // w0
  int v13; // w0
  int v14; // w0
  int v15; // w0
  __int64 v16; // x0
  int v17; // w0
  __int64 v18; // x0
  int v19; // w0
  __int64 v20; // x0
  unsigned __int64 v21; // x8
  __int64 v22; // x9
  unsigned __int64 v23; // x9
  unsigned __int64 v24; // x8
  unsigned __int64 v25; // x8
  unsigned __int64 v26; // x10
  unsigned __int64 v27; // x11
  bool v28; // cf
  unsigned __int64 v29; // x8
  __int64 v30; // x21
  __int64 v31; // x0
  int v32; // w0
  int v33; // w0
  int v34; // w0
  int v35; // w0
  int v36; // w0
  int v37; // w0
  __int64 v38; // x0
  int v39; // w0
  __int64 v40; // x0
  int v41; // w0
  __int64 v42; // x0
  int v43; // w0
  __int64 v44; // x0
  int v45; // w0
  _BYTE *v46; // x0
  __int64 (__fastcall *v47)(_QWORD, _QWORD, _BYTE *); // x3

  if ( !a2 )
    sub_100529720();
  v4 = a3;
  v6 = result;
  v7 = *(_QWORD *)(result + 8224);
  if ( v7 == -1 )
  {
    *(_QWORD *)(result + 8216) = a2;
    *(_QWORD *)(result + 8224) = a2;
    *(_QWORD *)(result + 8232) = a2;
    *(_QWORD *)(result + 8240) = a2 >> 1;
    *(_QWORD *)(result + 8256) = a4;
  }
  else
  {
    if ( (*(_BYTE *)(result + 9984) & 0x80) != 0 )
    {
      v22 = *(_QWORD *)(result + 7312);
      if ( !v22 )
        sub_1005296F8();
      v23 = *(_QWORD *)(v22 + 272);
      if ( a3 >= v23 )
        v4 = v23;
    }
    else if ( a3 && v7 <= a2 && v7 + a3 > a2 )
    {
      if ( (*(_QWORD *)(result + 8472) || *(_QWORD *)(result + 8480)) && (*(_BYTE *)(result + 8488) & 8) != 0 )
      {
        v8 = ngtcp2_fmt_write_str(*(_QWORD *)(result + 8568), "I");
        v9 = ngtcp2_log_timestamp(v6 + 8472);
        v10 = ngtcp2_fmt_write_uint64w(v8, v9, 8);
        v11 = ngtcp2_fmt_write_str(v10, " 0x");
        v12 = ngtcp2_fmt_write_str(v11, (char *)(v6 + 8520));
        v13 = ngtcp2_fmt_write_str(v12, " ");
        v14 = ngtcp2_fmt_write_str(v13, "ldc");
        v15 = ngtcp2_fmt_write_str(v14, " ");
        v16 = ngtcp2_fmt_write_str(v15, "ignore rtt sample because ack_delay is too large latest_rtt=");
        v17 = ngtcp2_fmt_write_uint64(v16, a2 / 0xF4240);
        v18 = ngtcp2_fmt_write_str(v17, " min_rtt=");
        v19 = ngtcp2_fmt_write_uint64(v18, *(_QWORD *)(v6 + 8224) / 0xF4240uLL);
        v20 = ngtcp2_fmt_write_str(v19, " ack_delay=");
        v21 = (v4 * (unsigned __int128)0x431BDE82D7B634DBuLL) >> 64;
        goto LABEL_27;
      }
      return result;
    }
    *(_QWORD *)(result + 8216) = a2;
    if ( v7 >= a2 )
      v7 = a2;
    *(_QWORD *)(result + 8224) = v7;
    if ( v4 + v7 <= a2 )
      v24 = v4;
    else
      v24 = 0;
    v25 = a2 - v24;
    v26 = *(_QWORD *)(result + 8232);
    v27 = v25 - v26;
    v28 = v26 >= v25;
    v29 = v26 - v25;
    if ( !v28 )
      v29 = v27;
    *(_QWORD *)(result + 8240) = (v29 + 3LL * *(_QWORD *)(result + 8240)) >> 2;
    *(_QWORD *)(result + 8232) = (v27 + 8 * v26) >> 3;
  }
  if ( (*(_QWORD *)(result + 8472) || *(_QWORD *)(result + 8480)) && (*(_BYTE *)(result + 8488) & 8) != 0 )
  {
    v30 = ngtcp2_fmt_write_str(*(_QWORD *)(result + 8568), "I");
    v31 = ngtcp2_log_timestamp(v6 + 8472);
    v32 = ngtcp2_fmt_write_uint64w(v30, v31, 8);
    v33 = ngtcp2_fmt_write_str(v32, " 0x");
    v34 = ngtcp2_fmt_write_str(v33, (char *)(v6 + 8520));
    v35 = ngtcp2_fmt_write_str(v34, " ");
    v36 = ngtcp2_fmt_write_str(v35, "ldc");
    v37 = ngtcp2_fmt_write_str(v36, " ");
    v38 = ngtcp2_fmt_write_str(v37, "latest_rtt=");
    v39 = ngtcp2_fmt_write_uint64(v38, *(_QWORD *)(v6 + 8216) / 0xF4240uLL);
    v40 = ngtcp2_fmt_write_str(v39, " min_rtt=");
    v41 = ngtcp2_fmt_write_uint64(v40, *(_QWORD *)(v6 + 8224) / 0xF4240uLL);
    v42 = ngtcp2_fmt_write_str(v41, " smoothed_rtt=");
    v43 = ngtcp2_fmt_write_uint64(v42, *(_QWORD *)(v6 + 8232) / 0xF4240uLL);
    v44 = ngtcp2_fmt_write_str(v43, " rttvar=");
    v45 = ngtcp2_fmt_write_uint64(v44, *(_QWORD *)(v6 + 8240) / 0xF4240uLL);
    v20 = ngtcp2_fmt_write_str(v45, " ack_delay=");
    v21 = (v4 * (unsigned __int128)0x431BDE82D7B634DBuLL) >> 64;
LABEL_27:
    v46 = (_BYTE *)ngtcp2_fmt_write_uint64(v20, v21 >> 18);
    *v46 = 0;
    v47 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))(v6 + 8472);
    if ( v47 )
      return v47(*(_QWORD *)(v6 + 8512), *(_QWORD *)(v6 + 8568), &v46[-*(_QWORD *)(v6 + 8568)]);
    else
      return (*(__int64 (**)(_QWORD, const char *, ...))(v6 + 8480))(
               *(_QWORD *)(v6 + 8512),
               "%s",
               *(const char **)(v6 + 8568));
  }
  return result;
}
