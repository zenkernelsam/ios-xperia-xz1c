// _nghttp3_ringbuf_push_back @ 0x10046c498
__int64 __fastcall nghttp3_ringbuf_push_back(_QWORD *a1)
{
  __int64 v1; // x8
  __int64 v2; // x9
  __int64 v3; // x11
  __int64 v4; // x10

  v1 = a1[4];
  v2 = a1[5];
  v3 = a1[2];
  v4 = v3 - 1;
  if ( v2 == v3 )
    a1[4] = v4 & (v1 + 1);
  else
    a1[5] = v2 + 1;
  return *a1 + a1[3] * (v4 & (v2 + v1));
}
