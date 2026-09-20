// _nghttp3_qpack_decoder_set_max_dtable_capacity @ 0x10046ab0c
__int64 __fastcall nghttp3_qpack_decoder_set_max_dtable_capacity(_QWORD *a1, unsigned __int64 a2)
{
  __int64 v5; // x21
  __int64 v6; // x8
  __int64 v7; // x0
  _QWORD *v8; // x22

  if ( a1[9] < a2 )
    return 4294967195LL;
  a1[10] = a2;
  v5 = a1[6];
  while ( a1[7] > a2 )
  {
    v6 = a1[5];
    if ( !v6 )
      sub_100526F70();
    v7 = nghttp3_ringbuf_get(a1, v6 - 1);
    v8 = *(_QWORD **)v7;
    a1[7] = a1[7] - (*(_QWORD *)(**(_QWORD **)v7 + 16LL) + *(_QWORD *)(*(_QWORD *)(*(_QWORD *)v7 + 8LL) + 16LL)) - 32LL;
    nghttp3_ringbuf_pop_back(a1);
    nghttp3_rcbuf_decref(v8[1]);
    nghttp3_rcbuf_decref(*v8);
    nghttp3_mem_free(v5, (__int64)v8);
  }
  return 0;
}
