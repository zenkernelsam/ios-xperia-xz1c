// _ngtcp2_rtb_remove_excessive_lost_pkt @ 0x100496040
_DWORD *__fastcall ngtcp2_rtb_remove_excessive_lost_pkt(__int64 *a1, unsigned __int64 a2)
{
  _DWORD *result; // x0
  __int64 v5; // x1
  _QWORD *v6; // x0
  __int64 v7; // x27
  __int64 v8; // x8
  __int64 v9; // x28
  unsigned __int64 v10; // x0
  __int64 v11; // x0
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x0
  __int64 v16; // x0
  _BYTE *v17; // x0
  _BYTE *v18; // x0
  __int64 v19; // x8
  __int64 v20; // x28
  _DWORD *v21; // [xsp+10h] [xbp-60h] BYREF
  __int64 i; // [xsp+18h] [xbp-58h]

  result = ngtcp2_ksl_end((__int64)(a1 + 2));
  v21 = result;
  for ( i = v5; a1[30] > a2; result = ngtcp2_opl_push((_QWORD *)(v20 + 56), (_QWORD *)v7) )
  {
    if ( i != v21[70] || *(_QWORD *)v21 )
      sub_10052BA70();
    v6 = ngtcp2_ksl_it_prev(&v21, v5);
    v7 = *(_QWORD *)&v21[2 * i + 4];
    if ( (*(_WORD *)(v7 + 112) & 0x10) == 0 )
      sub_10052BAC0(v6);
    v8 = a1[20];
    if ( (*(_QWORD *)v8 || *(_QWORD *)(v8 + 8)) && (*(_BYTE *)(v8 + 16) & 8) != 0 )
    {
      v9 = ngtcp2_fmt_write_str(*(_QWORD *)(v8 + 96), "I");
      v10 = ngtcp2_log_timestamp(a1[20]);
      v11 = ngtcp2_fmt_write_uint64w(v9, v10, 8u);
      v12 = ngtcp2_fmt_write_str(v11, " 0x");
      v13 = ngtcp2_fmt_write_str(v12, (char *)(a1[20] + 48));
      v14 = ngtcp2_fmt_write_str(v13, " ");
      v15 = ngtcp2_fmt_write_str(v14, "ldc");
      v16 = ngtcp2_fmt_write_str(v15, " ");
      v17 = (_BYTE *)ngtcp2_fmt_write_str(v16, "removing stale lost pkn=");
      v18 = (_BYTE *)ngtcp2_fmt_write_int64(v17, *(_QWORD *)(v7 + 8));
      *v18 = 0;
      v19 = a1[20];
      if ( *(_QWORD *)v19 )
        (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v19)(
          *(_QWORD *)(v19 + 40),
          *(_QWORD *)(v19 + 96),
          &v18[-*(_QWORD *)(v19 + 96)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v19 + 8))(*(_QWORD *)(v19 + 40), "%s", *(const char **)(v19 + 96));
    }
    --a1[30];
    if ( (*(_WORD *)(v7 + 112) & 0x280) != 0 )
      --a1[31];
    if ( (unsigned int)ngtcp2_ksl_remove_hint((__int64)(a1 + 2), &v21, (__int64 *)&v21, v7 + 8) )
      sub_10052BA98();
    v20 = a1[1];
    ngtcp2_frame_chain_list_objalloc_del(*(_QWORD **)(v7 + 24), *a1, a1[22]);
    *(_QWORD *)(v7 + 24) = 0;
  }
  return result;
}
