// _ngtcp2_log_pkt_lost @ 0x10048d130
__int64 __fastcall ngtcp2_log_pkt_lost(__int64 result, __int64 a2, char a3, char a4, __int64 a5)
{
  __int64 v9; // x19
  __int64 v10; // x0
  __int64 v11; // x0
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x0
  __int64 v16; // x0
  _BYTE *v17; // x0
  __int64 v18; // x0
  __int64 v19; // x23
  char *v20; // x0
  __int64 v21; // x0
  __int64 v22; // x0
  _BYTE *v23; // x0
  _OWORD v24[6]; // [xsp+10h] [xbp-B0h] BYREF
  __int128 v25; // [xsp+70h] [xbp-50h]

  v9 = result;
  if ( (*(_QWORD *)result || *(_QWORD *)(result + 8)) && (*(_BYTE *)(result + 16) & 8) != 0 )
  {
    v10 = ngtcp2_fmt_write_str(*(_QWORD *)(result + 96), "I");
    v11 = ngtcp2_fmt_write_uint64w(v10, (*(_QWORD *)(v9 + 32) - *(_QWORD *)(v9 + 24)) / 0xF4240uLL, 8u);
    v12 = ngtcp2_fmt_write_str(v11, " 0x");
    v13 = ngtcp2_fmt_write_str(v12, (char *)(v9 + 48));
    v14 = ngtcp2_fmt_write_str(v13, " ");
    v15 = ngtcp2_fmt_write_str(v14, "ldc");
    v16 = ngtcp2_fmt_write_str(v15, " ");
    v17 = (_BYTE *)ngtcp2_fmt_write_str(v16, "pkn=");
    v18 = ngtcp2_fmt_write_int64(v17, a2);
    v19 = ngtcp2_fmt_write_str(v18, " lost type=");
    v25 = 0u;
    memset(v24, 0, sizeof(v24));
    BYTE12(v25) = a3;
    BYTE13(v25) = a4;
    v20 = (char *)sub_10048BC70(v24);
    v21 = ngtcp2_fmt_write_str(v19, v20);
    v22 = ngtcp2_fmt_write_str(v21, " sent_ts=");
    v23 = (_BYTE *)ngtcp2_fmt_write_uint64(v22, a5);
    *v23 = 0;
    if ( *(_QWORD *)v9 )
      return (*(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))v9)(
               *(_QWORD *)(v9 + 40),
               *(_QWORD *)(v9 + 96),
               &v23[-*(_QWORD *)(v9 + 96)]);
    else
      return (*(__int64 (**)(_QWORD, const char *, ...))(v9 + 8))(*(_QWORD *)(v9 + 40), "%s", *(const char **)(v9 + 96));
  }
  return result;
}
