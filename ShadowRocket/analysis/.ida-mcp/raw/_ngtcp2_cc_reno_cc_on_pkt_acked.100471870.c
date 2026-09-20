// _ngtcp2_cc_reno_cc_on_pkt_acked @ 0x100471870
__int64 __fastcall ngtcp2_cc_reno_cc_on_pkt_acked(__int64 result, _QWORD *a2, __int64 a3)
{
  unsigned __int64 v3; // x9
  bool v4; // cf
  _QWORD *v7; // x19
  unsigned __int64 v8; // x8
  __int64 v9; // x8
  __int64 v10; // x22
  __int64 v11; // x0
  int v12; // w0
  int v13; // w0
  int v14; // w0
  int v15; // w0
  int v16; // w0
  int v17; // w0
  __int64 v18; // x0
  int v19; // w0
  __int64 v20; // x0
  _BYTE *v21; // x0
  __int64 v22; // x8
  __int64 (__fastcall *v23)(_QWORD, _QWORD, _BYTE *); // x3
  unsigned __int64 v24; // x9

  v3 = a2[16];
  v4 = v3 != -1 && v3 >= *(_QWORD *)(a3 + 24);
  if ( !v4 && !*(_DWORD *)(a3 + 48) )
  {
    v7 = (_QWORD *)result;
    v8 = a2[14];
    if ( v8 >= a2[15] )
    {
      v24 = *(_QWORD *)(result + 72) + *(_QWORD *)(a3 + 8) * a2[18];
      *(_QWORD *)(result + 72) = v24 % v8;
      a2[14] = v24 / v8 + v8;
      return sub_100471B88(a2);
    }
    else
    {
      a2[14] = *(_QWORD *)(a3 + 8) + v8;
      result = sub_100471B88(a2);
      v9 = *v7;
      if ( (*(_QWORD *)*v7 || *(_QWORD *)(v9 + 8)) && (*(_BYTE *)(v9 + 16) & 0x40) != 0 )
      {
        v10 = ngtcp2_fmt_write_str(*(_QWORD *)(v9 + 96), "I");
        v11 = ngtcp2_log_timestamp(*v7);
        v12 = ngtcp2_fmt_write_uint64w(v10, v11, 8);
        v13 = ngtcp2_fmt_write_str(v12, " 0x");
        v14 = ngtcp2_fmt_write_str(v13, (char *)(*v7 + 48LL));
        v15 = ngtcp2_fmt_write_str(v14, " ");
        v16 = ngtcp2_fmt_write_str(v15, "cca");
        v17 = ngtcp2_fmt_write_str(v16, " ");
        v18 = ngtcp2_fmt_write_str(v17, "pkn=");
        v19 = ngtcp2_fmt_write_int64(v18, *(_QWORD *)a3);
        v20 = ngtcp2_fmt_write_str(v19, " acked, slow start cwnd=");
        v21 = (_BYTE *)ngtcp2_fmt_write_uint64(v20, a2[14]);
        *v21 = 0;
        v22 = *v7;
        v23 = *(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))*v7;
        if ( v23 )
          return v23(*(_QWORD *)(v22 + 40), *(_QWORD *)(*v7 + 96LL), &v21[-*(_QWORD *)(*v7 + 96LL)]);
        else
          return (*(__int64 (**)(_QWORD, const char *, ...))(v22 + 8))(
                   *(_QWORD *)(v22 + 40),
                   "%s",
                   *(const char **)(*v7 + 96LL));
      }
    }
  }
  return result;
}
