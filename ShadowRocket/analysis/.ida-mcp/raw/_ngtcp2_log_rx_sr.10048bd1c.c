// _ngtcp2_log_rx_sr @ 0x10048bd1c
__int64 __fastcall ngtcp2_log_rx_sr(__int64 result, __int64 a2)
{
  __int64 v3; // x19
  __int64 v4; // x0
  __int64 v5; // x0
  __int64 v6; // x0
  __int64 v7; // x0
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x0
  __int64 v11; // x0
  _BYTE *v12; // x0
  __int64 v13; // x0
  __int64 v14; // x21
  char *v15; // x0
  __int64 v16; // x0
  __int64 v17; // x0
  __int64 v18; // x0
  __int64 v19; // x0
  _BYTE *v20; // x0
  _BYTE v21[108]; // [xsp+10h] [xbp-A0h] BYREF
  char v22; // [xsp+7Ch] [xbp-34h]
  __int16 v23; // [xsp+7Dh] [xbp-33h]
  char v24; // [xsp+7Fh] [xbp-31h]

  v3 = result;
  if ( (*(_QWORD *)result || *(_QWORD *)(result + 8)) && (*(_BYTE *)(result + 16) & 2) != 0 )
  {
    memset(v21, 0, sizeof(v21));
    v23 = 0;
    v24 = 0;
    v22 = -127;
    v4 = ngtcp2_fmt_write_str(*(_QWORD *)(result + 96), "I");
    v5 = ngtcp2_fmt_write_uint64w(v4, (*(_QWORD *)(v3 + 32) - *(_QWORD *)(v3 + 24)) / 0xF4240uLL, 8u);
    v6 = ngtcp2_fmt_write_str(v5, " 0x");
    v7 = ngtcp2_fmt_write_str(v6, (char *)(v3 + 48));
    v8 = ngtcp2_fmt_write_str(v7, " ");
    v9 = ngtcp2_fmt_write_str(v8, "pkt");
    v10 = ngtcp2_fmt_write_str(v9, " ");
    v11 = ngtcp2_fmt_write_str(v10, "rx");
    v12 = (_BYTE *)ngtcp2_fmt_write_str(v11, " ");
    v13 = ngtcp2_fmt_write_int64(v12, 0);
    v14 = ngtcp2_fmt_write_str(v13, " ");
    v15 = (char *)sub_10048BC70(v21);
    v16 = ngtcp2_fmt_write_str(v14, v15);
    v17 = ngtcp2_fmt_write_str(v16, " token=0x");
    v18 = ngtcp2_fmt_write_stateless_reset_token(v17, a2);
    v19 = ngtcp2_fmt_write_str(v18, " randlen=");
    v20 = (_BYTE *)ngtcp2_fmt_write_uint64(v19, *(_QWORD *)(a2 + 24));
    *v20 = 0;
    if ( *(_QWORD *)v3 )
      return (*(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))v3)(
               *(_QWORD *)(v3 + 40),
               *(_QWORD *)(v3 + 96),
               &v20[-*(_QWORD *)(v3 + 96)]);
    else
      return (*(__int64 (**)(_QWORD, const char *, ...))(v3 + 8))(*(_QWORD *)(v3 + 40), "%s", *(const char **)(v3 + 96));
  }
  return result;
}
