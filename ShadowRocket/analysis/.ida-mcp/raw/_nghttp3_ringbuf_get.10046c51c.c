// _nghttp3_ringbuf_get @ 0x10046c51c
__int64 __fastcall nghttp3_ringbuf_get(_QWORD *a1, unsigned __int64 a2)
{
  if ( a1[5] <= a2 )
    sub_100527268(a1, a2);
  return *a1 + ((a1[2] - 1LL) & (a1[4] + a2)) * a1[3];
}
