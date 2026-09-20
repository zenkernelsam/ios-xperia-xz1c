// _ngtcp2_pv_validate @ 0x10049174c
__int64 __fastcall ngtcp2_pv_validate(__int64 a1, _BYTE *a2, __int64 a3)
{
  __int64 v3; // x24
  __int64 v7; // x22
  __int64 v8; // x23
  __int64 v10; // x8
  __int64 v11; // x20
  unsigned __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x0
  __int64 v16; // x0
  __int64 v17; // x0
  __int64 v18; // x0
  _BYTE *v19; // x0
  __int64 v20; // x8

  v3 = *(_QWORD *)(a1 + 456);
  if ( !v3 )
    return 4294967092LL;
  v7 = 0;
  while ( 1 )
  {
    v8 = ngtcp2_ringbuf_get(a1 + 416, v7);
    if ( (unsigned int)ngtcp2_cmemeq(v8 + 9, a3, 8) )
      break;
    if ( v3 == ++v7 )
      return 4294967095LL;
  }
  *a2 = *(_BYTE *)(v8 + 8);
  v10 = *(_QWORD *)(a1 + 8);
  if ( (*(_QWORD *)v10 || *(_QWORD *)(v10 + 8)) && (*(_BYTE *)(v10 + 16) & 0x20) != 0 )
  {
    v11 = ngtcp2_fmt_write_str(*(_QWORD *)(v10 + 96), "I");
    v12 = ngtcp2_log_timestamp(*(_QWORD *)(a1 + 8));
    v13 = ngtcp2_fmt_write_uint64w(v11, v12, 8u);
    v14 = ngtcp2_fmt_write_str(v13, " 0x");
    v15 = ngtcp2_fmt_write_str(v14, (char *)(*(_QWORD *)(a1 + 8) + 48LL));
    v16 = ngtcp2_fmt_write_str(v15, " ");
    v17 = ngtcp2_fmt_write_str(v16, "ptv");
    v18 = ngtcp2_fmt_write_str(v17, " ");
    v19 = (_BYTE *)ngtcp2_fmt_write_str(v18, "path has been validated");
    *v19 = 0;
    v20 = *(_QWORD *)(a1 + 8);
    if ( *(_QWORD *)v20 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v20)(
        *(_QWORD *)(v20 + 40),
        *(_QWORD *)(v20 + 96),
        &v19[-*(_QWORD *)(v20 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v20 + 8))(*(_QWORD *)(v20 + 40), "%s", *(const char **)(v20 + 96));
  }
  return 0;
}
