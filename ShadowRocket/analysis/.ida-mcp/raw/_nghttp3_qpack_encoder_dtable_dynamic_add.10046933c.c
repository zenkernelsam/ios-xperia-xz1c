// _nghttp3_qpack_encoder_dtable_dynamic_add @ 0x10046933c
__int64 __fastcall nghttp3_qpack_encoder_dtable_dynamic_add(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v7; // x22
  __int64 v8; // x0
  __int64 v10; // [xsp+8h] [xbp-38h] BYREF
  __int64 v11; // [xsp+10h] [xbp-30h] BYREF
  int v12; // [xsp+18h] [xbp-28h]
  char v13; // [xsp+1Ch] [xbp-24h]

  v7 = nghttp3_rcbuf_new2(&v11, *(_QWORD *)(a3 + 8), *(_QWORD *)(a3 + 24), *(_QWORD *)(a1 + 48));
  if ( !(_DWORD)v7 )
  {
    v8 = nghttp3_qpack_context_dtable_get(a1, a2);
    v10 = *(_QWORD *)v8;
    v12 = *(_DWORD *)(v8 + 16);
    v13 = 0;
    nghttp3_rcbuf_incref(v10);
    v7 = nghttp3_qpack_context_dtable_add(a1, &v10, a1 + 112, a4);
    nghttp3_rcbuf_decref(v11);
    nghttp3_rcbuf_decref(v10);
  }
  return v7;
}
