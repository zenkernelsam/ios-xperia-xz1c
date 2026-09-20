// _ngtcp2_conn_discard_handshake_state @ 0x100474294
__int64 __fastcall ngtcp2_conn_discard_handshake_state(__int64 result, __int64 a2)
{
  __int64 v3; // x20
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

  if ( *(_QWORD *)(result + 712) )
  {
    v3 = result;
    if ( (*(_QWORD *)(result + 8472) || *(_QWORD *)(result + 8480)) && (*(_BYTE *)(result + 8488) & 1) != 0 )
    {
      v4 = ngtcp2_fmt_write_str(*(_QWORD *)(result + 8568), "I");
      v5 = ngtcp2_log_timestamp(v3 + 8472);
      v6 = ngtcp2_fmt_write_uint64w(v4, v5, 8);
      v7 = ngtcp2_fmt_write_str(v6, " 0x");
      v8 = ngtcp2_fmt_write_str(v7, (char *)(v3 + 8520));
      v9 = ngtcp2_fmt_write_str(v8, " ");
      v10 = ngtcp2_fmt_write_str(v9, "con");
      v11 = ngtcp2_fmt_write_str(v10, " ");
      v12 = (_BYTE *)ngtcp2_fmt_write_str(v11, "discarding Handshake packet number space");
      *v12 = 0;
      v13 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(v3 + 8472);
      if ( v13 )
        v13(*(_QWORD *)(v3 + 8512), *(_QWORD *)(v3 + 8568), &v12[-*(_QWORD *)(v3 + 8568)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v3 + 8480))(*(_QWORD *)(v3 + 8512), "%s", *(const char **)(v3 + 8568));
    }
    return sub_1004741E8(v3, v3 + 712, a2);
  }
  return result;
}
