// _ngtcp2_ringbuf_get @ 0x100493e28
__int64 __fastcall ngtcp2_ringbuf_get(_QWORD *a1, unsigned __int64 a2)
{
  if ( a1[5] <= a2 )
    sub_10052B728(a1, a2);
  return *a1 + a1[3] * ((a1[4] + a2) & a1[2]);
}
