// _ngtcp2_ringbuf_push_front @ 0x100493d4c
__int64 __fastcall ngtcp2_ringbuf_push_front(_QWORD *a1)
{
  unsigned __int64 v1; // x9
  __int64 v2; // x10
  __int64 v3; // x8

  v1 = a1[5];
  v2 = a1[2];
  v3 = (a1[4] - 1LL) & v2;
  a1[4] = v3;
  if ( v1 < v2 + 1 )
    a1[5] = v1 + 1;
  return *a1 + a1[3] * v3;
}
