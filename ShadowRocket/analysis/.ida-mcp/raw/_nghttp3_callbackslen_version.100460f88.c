// _nghttp3_callbackslen_version @ 0x100460f88
__int64 __fastcall nghttp3_callbackslen_version(int a1)
{
  __int64 v2; // x0

  if ( (unsigned int)(a1 - 1) < 4 )
    return qword_10066A380[a1 - 1];
  v2 = nghttp3_unreachable_fail("nghttp3_callbacks.c", 78, "nghttp3_callbackslen_version");
  return nghttp3_objalloc_chunk_len_get(v2);
}
