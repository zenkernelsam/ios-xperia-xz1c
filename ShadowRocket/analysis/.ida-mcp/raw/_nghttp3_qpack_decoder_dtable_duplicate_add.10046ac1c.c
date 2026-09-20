// _nghttp3_qpack_decoder_dtable_duplicate_add @ 0x10046ac1c
__int64 __fastcall nghttp3_qpack_decoder_dtable_duplicate_add(__int64 a1)
{
  _QWORD *v2; // x0
  __int64 v3; // x19
  __int64 v4; // x20
  __int64 v5; // x21
  __int128 v7; // [xsp+0h] [xbp-40h] BYREF
  __int64 v8; // [xsp+10h] [xbp-30h]

  v2 = (_QWORD *)nghttp3_qpack_context_dtable_get(a1, *(_QWORD *)(a1 + 232));
  if ( (unsigned __int64)(*(_QWORD *)(*v2 + 16LL) + *(_QWORD *)(v2[1] + 16LL) + 32LL) > *(_QWORD *)(a1 + 80) )
    return 4294966894LL;
  v7 = *(_OWORD *)v2;
  v8 = v2[2];
  v4 = v7;
  nghttp3_rcbuf_incref(v7);
  v5 = *((_QWORD *)&v7 + 1);
  nghttp3_rcbuf_incref(*((_QWORD *)&v7 + 1));
  v3 = nghttp3_qpack_context_dtable_add(a1, &v7, 0, 0);
  nghttp3_rcbuf_decref(v5);
  nghttp3_rcbuf_decref(v4);
  return v3;
}
