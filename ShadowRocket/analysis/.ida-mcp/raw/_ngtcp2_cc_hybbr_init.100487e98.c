// _ngtcp2_cc_hybbr_init @ 0x100487e98
__int64 __fastcall ngtcp2_cc_hybbr_init(
        char *a1,
        __int64 (__fastcall **a2)(_QWORD, _QWORD, _QWORD),
        _QWORD *a3,
        __int64 (__fastcall **a4)(_QWORD, _QWORD, _QWORD),
        __int64 (__fastcall **a5)(_QWORD, _QWORD, _QWORD),
        unsigned int a6)
{
  __int64 v10; // x9
  __int64 (__fastcall **v11)(_QWORD, _QWORD, _QWORD); // x10
  unsigned int v12; // w8
  unsigned __int64 v13; // x22
  __int64 result; // x0
  __int64 v15; // x8
  unsigned __int64 v16; // x8
  __int64 v17; // x9
  __int64 v18; // x8
  __int64 v19; // x21
  __int64 v20; // x0
  __int64 v21; // x0
  __int64 v22; // x0
  __int64 v23; // x0
  __int64 v24; // x0
  __int64 v25; // x0
  __int64 v26; // x0
  __int64 v27; // x0
  _BYTE *v28; // x0
  __int64 v29; // x8
  __int64 (__fastcall *v30)(_QWORD, _QWORD, _BYTE *); // x3

  *((_OWORD *)a1 + 27) = 0u;
  *((_OWORD *)a1 + 28) = 0u;
  *((_OWORD *)a1 + 25) = 0u;
  *((_OWORD *)a1 + 26) = 0u;
  *((_OWORD *)a1 + 23) = 0u;
  *((_OWORD *)a1 + 24) = 0u;
  *((_OWORD *)a1 + 21) = 0u;
  *((_OWORD *)a1 + 22) = 0u;
  *((_OWORD *)a1 + 19) = 0u;
  *((_OWORD *)a1 + 20) = 0u;
  *((_OWORD *)a1 + 17) = 0u;
  *((_OWORD *)a1 + 18) = 0u;
  *((_OWORD *)a1 + 15) = 0u;
  *((_OWORD *)a1 + 16) = 0u;
  *((_OWORD *)a1 + 13) = 0u;
  *((_OWORD *)a1 + 14) = 0u;
  *((_OWORD *)a1 + 11) = 0u;
  *((_OWORD *)a1 + 12) = 0u;
  *((_OWORD *)a1 + 9) = 0u;
  *((_OWORD *)a1 + 10) = 0u;
  *((_OWORD *)a1 + 7) = 0u;
  *((_OWORD *)a1 + 8) = 0u;
  *((_OWORD *)a1 + 5) = 0u;
  *((_OWORD *)a1 + 6) = 0u;
  *((_OWORD *)a1 + 3) = 0u;
  *((_OWORD *)a1 + 4) = 0u;
  *((_OWORD *)a1 + 1) = 0u;
  *((_OWORD *)a1 + 2) = 0u;
  *(_OWORD *)a1 = 0u;
  *(_QWORD *)a1 = a2;
  *((_QWORD *)a1 + 1) = nullsub_8;
  *((_QWORD *)a1 + 2) = nullsub_9;
  *((_QWORD *)a1 + 3) = sub_1004881E0;
  *((_QWORD *)a1 + 4) = sub_10048831C;
  *((_QWORD *)a1 + 5) = sub_100488344;
  *((_QWORD *)a1 + 6) = sub_100488398;
  *((_QWORD *)a1 + 7) = sub_100488E88;
  *((_QWORD *)a1 + 10) = a4;
  *((_DWORD *)a1 + 41) = a6;
  v10 = a3[18];
  *((_QWORD *)a1 + 41) = 4 * v10;
  v11 = (__int64 (__fastcall **)(_QWORD, _QWORD, _QWORD))a3[14];
  *((_QWORD *)a1 + 8) = sub_100488EB4;
  *((_QWORD *)a1 + 9) = v11;
  *((_QWORD *)a1 + 39) = v11;
  *((_QWORD *)a1 + 40) = 10000 * v10;
  ngtcp2_wf_init(a1 + 88, 10);
  *((_QWORD *)a1 + 18) = 0;
  *((_QWORD *)a1 + 19) = a5;
  *((_QWORD *)a1 + 31) = 0;
  *((_QWORD *)a1 + 32) = 0;
  *((_DWORD *)a1 + 66) = 0;
  *((_QWORD *)a1 + 34) = -1;
  *((_DWORD *)a1 + 70) = 0;
  *((_DWORD *)a1 + 84) = 0;
  *((_QWORD *)a1 + 36) = 0;
  *((_QWORD *)a1 + 37) = 0;
  *((_QWORD *)a1 + 43) = *((_QWORD *)a1 + 40);
  *((_DWORD *)a1 + 88) = 0;
  *((_QWORD *)a1 + 45) = -1;
  *((_QWORD *)a1 + 29) = 0;
  *((_QWORD *)a1 + 30) = 0;
  *((_OWORD *)a1 + 23) = 0u;
  *((_OWORD *)a1 + 24) = 0u;
  *((_QWORD *)a1 + 56) = 0;
  *((_QWORD *)a1 + 57) = 0;
  *((_QWORD *)a1 + 53) = *((_QWORD *)a1 + 9);
  if ( a6 == 2 )
  {
    *(_OWORD *)(a1 + 184) = xmmword_10066FA70;
    *((_QWORD *)a1 + 28) = 2500;
    *((_QWORD *)a1 + 38) = 4;
    *((_DWORD *)a1 + 108) = 0;
    *((_DWORD *)a1 + 100) = 0;
    a1[416] = 2;
    *(_QWORD *)(a1 + 436) = 0x100000001LL;
    v12 = 3000;
  }
  else if ( a6 )
  {
    *(_OWORD *)(a1 + 184) = xmmword_10066FA90;
    *((_QWORD *)a1 + 28) = 2000;
    *((_QWORD *)a1 + 38) = 3;
    *((_DWORD *)a1 + 108) = 0;
    *((_DWORD *)a1 + 100) = 0;
    a1[416] = 2;
    v12 = 2885;
  }
  else
  {
    *(_OWORD *)(a1 + 184) = xmmword_10066FA80;
    *((_QWORD *)a1 + 28) = 1750;
    *((_QWORD *)a1 + 38) = 2;
    *((_DWORD *)a1 + 108) = 1;
    *((_DWORD *)a1 + 100) = 1;
    a1[416] = 1;
    v12 = 2250;
  }
  v13 = 1024000000000LL;
  *((_QWORD *)a1 + 25) = 0xF4240 / v12;
  result = sub_100488ECC(a1);
  if ( a3[5] != -1 )
  {
    v15 = a3[2];
    if ( v15 )
      v13 = 1024000 * v15;
  }
  v16 = v13 / *((_QWORD *)a1 + 23) / *((_QWORD *)a1 + 9);
  if ( v16 <= 1 )
    v16 = 1;
  v17 = 10LL * a3[18];
  a3[20] = v16;
  a3[21] = v17;
  v18 = *(_QWORD *)a1;
  if ( (**(_QWORD **)a1 || *(_QWORD *)(v18 + 8)) && (*(_BYTE *)(v18 + 16) & 0x40) != 0 )
  {
    v19 = ngtcp2_fmt_write_str(*(_QWORD *)(v18 + 96), "I");
    v20 = ngtcp2_log_timestamp(*(_QWORD *)a1);
    v21 = ngtcp2_fmt_write_uint64w(v19, v20, 8u);
    v22 = ngtcp2_fmt_write_str(v21, " 0x");
    v23 = ngtcp2_fmt_write_str(v22, (char *)(*(_QWORD *)a1 + 48LL));
    v24 = ngtcp2_fmt_write_str(v23, " ");
    v25 = ngtcp2_fmt_write_str(v24, "cca");
    v26 = ngtcp2_fmt_write_str(v25, " ");
    v27 = ngtcp2_fmt_write_str(v26, "hybbr initialized (profile=%d)");
    v28 = (_BYTE *)ngtcp2_fmt_write_uint64(v27, a6);
    *v28 = 0;
    v29 = *(_QWORD *)a1;
    v30 = **(__int64 (__fastcall ***)(_QWORD, _QWORD, _BYTE *))a1;
    if ( v30 )
      return v30(*(_QWORD *)(v29 + 40), *(_QWORD *)(*(_QWORD *)a1 + 96LL), &v28[-*(_QWORD *)(*(_QWORD *)a1 + 96LL)]);
    else
      return (*(__int64 (**)(_QWORD, const char *, ...))(v29 + 8))(
               *(_QWORD *)(v29 + 40),
               "%s",
               *(const char **)(*(_QWORD *)a1 + 96LL));
  }
  return result;
}
