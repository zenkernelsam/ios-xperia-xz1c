// _ngtcp2_cc_cubic_cc_on_spurious_congestion @ 0x100471ec0
double __fastcall ngtcp2_cc_cubic_cc_on_spurious_congestion(__int64 *a1, _QWORD *a2)
{
  unsigned __int64 v3; // x8
  __int128 v5; // q0
  __int128 v6; // q2
  __int64 v7; // x9
  __int64 v8; // x8
  __int64 v9; // x21
  __int64 v10; // x0
  int v11; // w0
  int v12; // w0
  int v13; // w0
  int v14; // w0
  int v15; // w0
  int v16; // w0
  __int64 v17; // x0
  _BYTE *v18; // x0
  __int64 v19; // x8
  void (__fastcall *v20)(_QWORD, _QWORD, _BYTE *); // x9

  a2[16] = -1;
  v3 = a1[28];
  if ( a2[14] < v3 )
  {
    v5 = *(_OWORD *)(a1 + 21);
    v6 = *(_OWORD *)(a1 + 25);
    *((_OWORD *)a1 + 7) = *(_OWORD *)(a1 + 23);
    *((_OWORD *)a1 + 8) = v6;
    a1[18] = a1[27];
    *((_OWORD *)a1 + 5) = *(_OWORD *)(a1 + 19);
    *((_OWORD *)a1 + 6) = v5;
    v7 = a1[29];
    a2[14] = v3;
    a2[15] = v7;
    sub_100471B88(a2);
    v8 = *a1;
    if ( (*(_QWORD *)*a1 || *(_QWORD *)(v8 + 8)) && (*(_BYTE *)(v8 + 16) & 0x40) != 0 )
    {
      v9 = ngtcp2_fmt_write_str(*(_QWORD *)(v8 + 96), "I");
      v10 = ngtcp2_log_timestamp(*a1);
      v11 = ngtcp2_fmt_write_uint64w(v9, v10, 8);
      v12 = ngtcp2_fmt_write_str(v11, " 0x");
      v13 = ngtcp2_fmt_write_str(v12, (char *)(*a1 + 48));
      v14 = ngtcp2_fmt_write_str(v13, " ");
      v15 = ngtcp2_fmt_write_str(v14, "cca");
      v16 = ngtcp2_fmt_write_str(v15, " ");
      v17 = ngtcp2_fmt_write_str(v16, "spurious congestion is detected and congestion state is restored cwnd=");
      v18 = (_BYTE *)ngtcp2_fmt_write_uint64(v17, a2[14]);
      *v18 = 0;
      v19 = *a1;
      v20 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))*a1;
      if ( v20 )
        v20(*(_QWORD *)(v19 + 40), *(_QWORD *)(*a1 + 96), &v18[-*(_QWORD *)(*a1 + 96)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v19 + 8))(*(_QWORD *)(v19 + 40), "%s", *(const char **)(*a1 + 96));
    }
  }
  a1[19] = 0;
  a1[20] = 0;
  a1[21] = 0;
  a1[22] = -1;
  *(_OWORD *)(a1 + 23) = xmmword_1006699E0;
  *(_OWORD *)(a1 + 25) = 0u;
  *(_OWORD *)(a1 + 27) = 0u;
  a1[29] = 0;
  return 0.0;
}
