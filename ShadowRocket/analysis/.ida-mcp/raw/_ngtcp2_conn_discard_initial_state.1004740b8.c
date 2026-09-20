// _ngtcp2_conn_discard_initial_state @ 0x1004740b8
double __fastcall ngtcp2_conn_discard_initial_state(__int64 a1, __int64 a2)
{
  __int64 v4; // x21
  __int64 v5; // x0
  int v6; // w0
  int v7; // w0
  int v8; // w0
  int v9; // w0
  int v10; // w0
  int v11; // w0
  _BYTE *v12; // x0
  void (__fastcall *v13)(_QWORD, _QWORD, _BYTE *); // x8
  double result; // d0

  if ( *(_QWORD *)(a1 + 704) )
  {
    if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(a1 + 8488) & 1) != 0 )
    {
      v4 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
      v5 = ngtcp2_log_timestamp(a1 + 8472);
      v6 = ngtcp2_fmt_write_uint64w(v4, v5, 8);
      v7 = ngtcp2_fmt_write_str(v6, " 0x");
      v8 = ngtcp2_fmt_write_str(v7, (char *)(a1 + 8520));
      v9 = ngtcp2_fmt_write_str(v8, " ");
      v10 = ngtcp2_fmt_write_str(v9, "con");
      v11 = ngtcp2_fmt_write_str(v10, " ");
      v12 = (_BYTE *)ngtcp2_fmt_write_str(v11, "discarding Initial packet number space");
      *v12 = 0;
      v13 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
      if ( v13 )
        v13(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v12[-*(_QWORD *)(a1 + 8568)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(*(_QWORD *)(a1 + 8512), "%s", *(const char **)(a1 + 8568));
    }
    sub_1004741E8(a1, a1 + 704, a2);
    sub_100473F24(a1);
    *(_OWORD *)(a1 + 8088) = 0u;
    *(_OWORD *)(a1 + 8104) = 0u;
    return 0.0;
  }
  return result;
}
