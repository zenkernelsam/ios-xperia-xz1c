// _nghttp3_qpack_decoder_dtable_dynamic_add @ 0x10046adfc
__int64 __fastcall nghttp3_qpack_decoder_dtable_dynamic_add(_QWORD *a1)
{
  _DWORD *v2; // x0
  __int64 v3; // x20
  __int64 v4; // x21
  __int64 v5; // x22
  _QWORD v7[2]; // [xsp+8h] [xbp-38h] BYREF
  int v8; // [xsp+18h] [xbp-28h]
  char v9; // [xsp+1Ch] [xbp-24h]

  v2 = (_DWORD *)nghttp3_qpack_context_dtable_get((__int64)a1, a1[29]);
  v3 = *(_QWORD *)v2;
  v4 = a1[25];
  if ( (unsigned __int64)(*(_QWORD *)(*(_QWORD *)v2 + 16LL) + *(_QWORD *)(v4 + 16) + 32LL) > a1[10] )
    return 4294966894LL;
  v7[0] = *(_QWORD *)v2;
  v7[1] = v4;
  v8 = v2[4];
  v9 = 0;
  nghttp3_rcbuf_incref(v3);
  v5 = nghttp3_qpack_context_dtable_add((__int64)a1, v7, 0, 0);
  nghttp3_rcbuf_decref(v4);
  a1[25] = 0;
  nghttp3_rcbuf_decref(v3);
  return v5;
}
