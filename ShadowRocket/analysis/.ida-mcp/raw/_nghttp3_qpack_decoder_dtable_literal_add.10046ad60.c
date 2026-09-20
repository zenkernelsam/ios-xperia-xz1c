// _nghttp3_qpack_decoder_dtable_literal_add @ 0x10046ad60
__int64 __fastcall nghttp3_qpack_decoder_dtable_literal_add(_QWORD *a1)
{
  __int64 v1; // x20
  __int64 v2; // x21
  __int64 v3; // x1
  __int64 v4; // x22
  _QWORD v7[2]; // [xsp+8h] [xbp-38h] BYREF
  int v8; // [xsp+18h] [xbp-28h]
  char v9; // [xsp+1Ch] [xbp-24h]

  v1 = a1[24];
  v2 = a1[25];
  v3 = *(_QWORD *)(v1 + 16);
  if ( (unsigned __int64)(v3 + *(_QWORD *)(v2 + 16) + 32) > a1[10] )
    return 4294966894LL;
  v7[0] = a1[24];
  v7[1] = v2;
  v8 = sub_100467F08(*(_QWORD *)(v1 + 8), v3);
  v9 = 0;
  v4 = nghttp3_qpack_context_dtable_add((__int64)a1, v7, 0, 0);
  nghttp3_rcbuf_decref(v2);
  a1[25] = 0;
  nghttp3_rcbuf_decref(v1);
  a1[24] = 0;
  return v4;
}
