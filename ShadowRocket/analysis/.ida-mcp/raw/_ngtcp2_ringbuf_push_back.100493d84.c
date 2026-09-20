// _ngtcp2_ringbuf_push_back @ 0x100493d84
__int64 __fastcall ngtcp2_ringbuf_push_back(_QWORD *a1)
{
  __int64 v1; // x8
  __int64 v2; // x9
  __int64 v3; // x10

  v1 = a1[4];
  v2 = a1[5];
  v3 = a1[2];
  if ( v2 == v3 + 1 )
    a1[4] = v3 & (v1 + 1);
  else
    a1[5] = v2 + 1;
  return *a1 + a1[3] * ((v2 + v1) & v3);
}
