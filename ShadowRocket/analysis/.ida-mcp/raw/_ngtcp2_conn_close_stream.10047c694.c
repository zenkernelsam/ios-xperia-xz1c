// _ngtcp2_conn_close_stream @ 0x10047c694
__int64 __fastcall ngtcp2_conn_close_stream(_QWORD *a1, __int64 a2)
{
  unsigned int (__fastcall *v4)(_QWORD *, _QWORD, _QWORD, __int64, _QWORD, _QWORD, _QWORD); // x8
  unsigned int v5; // w9
  int v6; // w10
  __int64 v7; // x3
  unsigned int (__fastcall *v8)(_QWORD *, _QWORD, _QWORD, _QWORD, _QWORD, _QWORD); // x8
  __int64 result; // x0
  __int64 v10; // x10

  v4 = (unsigned int (__fastcall *)(_QWORD *, _QWORD, _QWORD, __int64, _QWORD, _QWORD, _QWORD))a1[71];
  if ( !v4 )
  {
    v8 = (unsigned int (__fastcall *)(_QWORD *, _QWORD, _QWORD, _QWORD, _QWORD, _QWORD))a1[36];
    if ( v8
      && v8(
           a1,
           (*(_DWORD *)(a2 + 200) >> 8) & 1,
           *(_QWORD *)(a2 + 176),
           *(_QWORD *)(a2 + 192),
           a1[1246],
           *(_QWORD *)(a2 + 184)) )
    {
      return 4294966794LL;
    }
    goto LABEL_7;
  }
  v5 = *(_DWORD *)(a2 + 200);
  if ( (v5 & 0x10000) != 0 )
  {
    v10 = 96;
  }
  else
  {
    if ( (v5 & 0x4000) == 0 )
    {
      v6 = 0;
      v7 = 0;
      goto LABEL_16;
    }
    v10 = 160;
  }
  v7 = *(_QWORD *)(a2 + v10);
  v6 = 1;
LABEL_16:
  if ( v4(a1, v6 | (v5 >> 14) & 2, *(_QWORD *)(a2 + 176), v7, *(_QWORD *)(a2 + 104), a1[1246], *(_QWORD *)(a2 + 184)) )
    return 4294966794LL;
LABEL_7:
  result = ngtcp2_map_remove(a1 + 1020, *(_QWORD *)(a2 + 176));
  if ( (_DWORD)result )
  {
    if ( (_DWORD)result == -201 )
      sub_1005296D0();
  }
  else
  {
    if ( (unsigned int)ngtcp2_strm_is_tx_queued(a2) )
      ngtcp2_pq_remove(a1 + 739, a2);
    ngtcp2_strm_free(a2);
    ngtcp2_opl_push(a1 + 23, a2);
    return 0;
  }
  return result;
}
