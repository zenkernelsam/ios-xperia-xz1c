// _nghttp3_qpack_decoder_dtable_static_add @ 0x10046aea4
__int64 __fastcall nghttp3_qpack_decoder_dtable_static_add(_QWORD *a1)
{
  char *v1; // x8
  __int64 v2; // x20
  __int64 v3; // x21
  _QWORD v6[2]; // [xsp+8h] [xbp-38h] BYREF
  int v7; // [xsp+18h] [xbp-28h]
  char v8; // [xsp+1Ch] [xbp-24h]

  v1 = (char *)&unk_1007FF3D8 + 72 * a1[29];
  v2 = a1[25];
  if ( (unsigned __int64)(*((_QWORD *)v1 + 2) + *(_QWORD *)(v2 + 16) + 32LL) > a1[10] )
    return 4294966894LL;
  v6[0] = (char *)&unk_1007FF3D8 + 72 * a1[29];
  v6[1] = v2;
  v7 = *((_DWORD *)v1 + 16);
  v8 = 0;
  v3 = nghttp3_qpack_context_dtable_add((__int64)a1, v6, 0, 0);
  nghttp3_rcbuf_decref(v2);
  a1[25] = 0;
  return v3;
}
