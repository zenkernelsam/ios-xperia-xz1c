// _ngtcp2_conn_extend_max_stream_offset @ 0x10047ca18
__int64 __fastcall ngtcp2_conn_extend_max_stream_offset(__int64 a1, char a2, unsigned __int64 a3)
{
  __int64 result; // x0
  _QWORD *v6; // x20
  unsigned __int64 v7; // x8
  __int64 v8; // x8

  if ( (a2 & 2) != 0 && (a2 & 1) == *(_DWORD *)(a1 + 9992) )
    return 4294967095LL;
  result = ngtcp2_map_find(a1 + 8160);
  if ( result )
  {
    v6 = (_QWORD *)result;
    if ( a3 >> 62 || (v7 = *(_QWORD *)(result + 144), v7 > 0x3FFFFFFFFFFFFFFFLL - a3) )
      v8 = 0x3FFFFFFFFFFFFFFFLL;
    else
      v8 = v7 + a3;
    *(_QWORD *)(result + 144) = v8;
    if ( (*(_BYTE *)(result + 200) & 0x11) != 0
      || (unsigned int)ngtcp2_strm_is_tx_queued(result)
      || v6[19] >= (unsigned __int64)(4LL * (v6[18] - v6[17])) )
    {
      return 0;
    }
    else
    {
      if ( !(unsigned int)ngtcp2_pq_empty(a1 + 5912) )
        v6[1] = *(_QWORD *)(ngtcp2_conn_tx_strmq_top(a1) + 8);
      v6[1] = ngtcp2_conn_tx_strmq_first_cycle(a1);
      return ngtcp2_pq_push(a1 + 5912, v6);
    }
  }
  return result;
}
