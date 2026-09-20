// _ngtcp2_ringbuf_pop_back @ 0x100493de4
__int64 __fastcall ngtcp2_ringbuf_pop_back(__int64 result, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(result + 40);
  if ( !v2 )
    sub_10052B6D8(result, a2);
  *(_QWORD *)(result + 40) = v2 - 1;
  return result;
}
