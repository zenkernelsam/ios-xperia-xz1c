// _ngtcp2_rtb_remove_expired_lost_pkt @ 0x100496230
__int64 *__fastcall ngtcp2_rtb_remove_expired_lost_pkt(__int64 *result, unsigned __int64 a2, __int64 a3)
{
  __int64 *v5; // x21
  __int64 v6; // x1
  __int64 v7; // x28
  __int64 v8; // x8
  __int64 v9; // x27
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
  __int64 v20; // x27
  __int64 *v21; // [xsp+10h] [xbp-60h] BYREF
  __int64 i; // [xsp+18h] [xbp-58h]

  if ( result[30] )
  {
    v5 = result;
    result = (__int64 *)ngtcp2_ksl_end((__int64)(result + 2));
    v21 = result;
    for ( i = v6; v5[30]; result = ngtcp2_opl_push((_QWORD *)(v20 + 56), (_QWORD *)v7) )
    {
      if ( i != *((_DWORD *)v21 + 70) || *v21 )
        sub_10052BAE8();
      result = ngtcp2_ksl_it_prev(&v21, v6);
      v7 = v21[i + 2];
      if ( (*(_WORD *)(v7 + 112) & 0x10) == 0 )
        sub_10052BB38(result);
      if ( a3 - *(_QWORD *)(v7 + 40) < a2 )
        break;
      v8 = v5[20];
      if ( (*(_QWORD *)v8 || *(_QWORD *)(v8 + 8)) && (*(_BYTE *)(v8 + 16) & 8) != 0 )
      {
        v9 = ngtcp2_fmt_write_str(*(_QWORD *)(v8 + 96), "I");
        v10 = ngtcp2_log_timestamp(v5[20]);
        v11 = ngtcp2_fmt_write_uint64w(v9, v10, 8u);
        v12 = ngtcp2_fmt_write_str(v11, " 0x");
        v13 = ngtcp2_fmt_write_str(v12, (char *)(v5[20] + 48));
        v14 = ngtcp2_fmt_write_str(v13, " ");
        v15 = ngtcp2_fmt_write_str(v14, "ldc");
        v16 = ngtcp2_fmt_write_str(v15, " ");
        v17 = (_BYTE *)ngtcp2_fmt_write_str(v16, "removing stale lost pkn=");
        v18 = (_BYTE *)ngtcp2_fmt_write_int64(v17, *(_QWORD *)(v7 + 8));
        *v18 = 0;
        v19 = v5[20];
        if ( *(_QWORD *)v19 )
          (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v19)(
            *(_QWORD *)(v19 + 40),
            *(_QWORD *)(v19 + 96),
            &v18[-*(_QWORD *)(v19 + 96)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(v19 + 8))(*(_QWORD *)(v19 + 40), "%s", *(const char **)(v19 + 96));
      }
      --v5[30];
      if ( (*(_WORD *)(v7 + 112) & 0x280) != 0 )
        --v5[31];
      if ( (unsigned int)ngtcp2_ksl_remove_hint((__int64)(v5 + 2), &v21, (__int64 *)&v21, v7 + 8) )
        sub_10052BB10();
      v20 = v5[1];
      ngtcp2_frame_chain_list_objalloc_del(*(_QWORD **)(v7 + 24), *v5, v5[22]);
      *(_QWORD *)(v7 + 24) = 0;
    }
  }
  return result;
}
