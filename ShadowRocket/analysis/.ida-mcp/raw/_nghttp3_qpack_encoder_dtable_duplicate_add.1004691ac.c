// _nghttp3_qpack_encoder_dtable_duplicate_add @ 0x1004691ac
__int64 __fastcall nghttp3_qpack_encoder_dtable_duplicate_add(__int64 a1, __int64 a2)
{
  __int64 v3; // x20
  __int64 v4; // x21
  __int64 v5; // x22
  __int64 v6; // x19
  __int128 v8; // [xsp+0h] [xbp-40h] BYREF
  __int64 v9; // [xsp+10h] [xbp-30h]

  v3 = nghttp3_qpack_context_dtable_get(a1, a2);
  v8 = *(_OWORD *)v3;
  v9 = *(_QWORD *)(v3 + 16);
  v4 = v8;
  nghttp3_rcbuf_incref(v8);
  v5 = *((_QWORD *)&v8 + 1);
  nghttp3_rcbuf_incref(*((_QWORD *)&v8 + 1));
  v6 = nghttp3_qpack_context_dtable_add(a1, &v8, a1 + 112, *(unsigned int *)(v3 + 48));
  nghttp3_rcbuf_decref(v4);
  nghttp3_rcbuf_decref(v5);
  return v6;
}
