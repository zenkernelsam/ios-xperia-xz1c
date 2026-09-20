// _ngtcp2_ringbuf_resize @ 0x100493e04
__int64 __fastcall ngtcp2_ringbuf_resize(__int64 result, unsigned __int64 a2)
{
  if ( *(_QWORD *)(result + 16) + 1LL < a2 )
    sub_10052B700(result, a2);
  *(_QWORD *)(result + 40) = a2;
  return result;
}
