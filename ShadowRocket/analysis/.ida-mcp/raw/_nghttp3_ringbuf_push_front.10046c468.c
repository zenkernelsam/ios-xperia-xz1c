// _nghttp3_ringbuf_push_front @ 0x10046c468
__int64 __fastcall nghttp3_ringbuf_push_front(_QWORD *a1)
{
  __int64 v1; // x9
  unsigned __int64 v2; // x10
  __int64 v3; // x11
  __int64 v4; // x8
  __int64 v5; // x9

  v1 = a1[5];
  v2 = a1[2];
  v3 = a1[3];
  v4 = (v2 - 1) & (a1[4] - 1LL);
  if ( v2 >= v1 + 1 )
    v5 = v1 + 1;
  else
    v5 = a1[2];
  a1[4] = v4;
  a1[5] = v5;
  return *a1 + v3 * v4;
}
