// _ngtcp2_dcidtr_remove_stale_retired_dcid @ 0x10048702c
__int64 __fastcall ngtcp2_dcidtr_remove_stale_retired_dcid(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 (*a4)(void))
{
  unsigned __int64 v8; // x24
  unsigned __int64 v9; // x8
  __int64 result; // x0

  if ( !*(_QWORD *)(a1 + 2536) )
    return 0;
  v8 = ~a2;
  do
  {
    v9 = *(_QWORD *)(ngtcp2_ringbuf_get(a1 + 2496, 0) + 136);
    if ( v9 != -1 && (v9 >= v8 || v9 + a2 > a3) )
      break;
    result = a4();
    if ( (_DWORD)result )
      return result;
    ngtcp2_ringbuf_pop_front(a1 + 2496);
  }
  while ( *(_QWORD *)(a1 + 2536) );
  return 0;
}
