// _nghttp3_qpack_context_dtable_get @ 0x100469e78
__int64 __fastcall nghttp3_qpack_context_dtable_get(__int64 a1, unsigned __int64 a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v3; // x1

  v2 = *(_QWORD *)(a1 + 96);
  if ( v2 <= a2 )
    sub_100526D68();
  v3 = v2 + ~a2;
  if ( v3 >= *(_QWORD *)(a1 + 40) )
    sub_100526D90();
  return *(_QWORD *)nghttp3_ringbuf_get(a1, v3);
}
