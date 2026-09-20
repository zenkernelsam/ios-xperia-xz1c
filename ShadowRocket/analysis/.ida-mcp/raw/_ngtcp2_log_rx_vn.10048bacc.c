// _ngtcp2_log_rx_vn @ 0x10048bacc
__int64 __fastcall ngtcp2_log_rx_vn(__int64 result, __int64 a2, unsigned int *a3, __int64 a4)
{
  __int64 v4; // x19
  __int64 v7; // x22
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x0
  __int64 v11; // x0
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x0
  _BYTE *v16; // x0
  __int64 v17; // x0
  __int64 v18; // x23
  char *v19; // x0
  __int64 v20; // x0
  __int64 v21; // x0
  unsigned int v22; // t1
  _BYTE *v23; // x0

  v4 = a4;
  v7 = result;
  if ( (*(_QWORD *)result || *(_QWORD *)(result + 8)) && (*(_BYTE *)(result + 16) & 2) != 0 && a4 )
  {
    do
    {
      v8 = ngtcp2_fmt_write_str(*(_QWORD *)(v7 + 96), "I");
      v9 = ngtcp2_fmt_write_uint64w(v8, (*(_QWORD *)(v7 + 32) - *(_QWORD *)(v7 + 24)) / 0xF4240uLL, 8u);
      v10 = ngtcp2_fmt_write_str(v9, " 0x");
      v11 = ngtcp2_fmt_write_str(v10, (char *)(v7 + 48));
      v12 = ngtcp2_fmt_write_str(v11, " ");
      v13 = ngtcp2_fmt_write_str(v12, "pkt");
      v14 = ngtcp2_fmt_write_str(v13, " ");
      v15 = ngtcp2_fmt_write_str(v14, "rx");
      v16 = (_BYTE *)ngtcp2_fmt_write_str(v15, " ");
      v17 = ngtcp2_fmt_write_int64(v16, *(_QWORD *)(a2 + 64));
      v18 = ngtcp2_fmt_write_str(v17, " ");
      v19 = (char *)sub_10048BC70(a2);
      v20 = ngtcp2_fmt_write_str(v18, v19);
      v21 = ngtcp2_fmt_write_str(v20, " v=0x");
      v22 = *a3++;
      v23 = (_BYTE *)ngtcp2_fmt_write_hexw(v21, v22, 8u);
      *v23 = 0;
      if ( *(_QWORD *)v7 )
        result = (*(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))v7)(
                   *(_QWORD *)(v7 + 40),
                   *(_QWORD *)(v7 + 96),
                   &v23[-*(_QWORD *)(v7 + 96)]);
      else
        result = (*(__int64 (**)(_QWORD, const char *, ...))(v7 + 8))(
                   *(_QWORD *)(v7 + 40),
                   "%s",
                   *(const char **)(v7 + 96));
      --v4;
    }
    while ( v4 );
  }
  return result;
}
