// _nghttp3_qpack_encoder_dtable_static_add @ 0x100469298
__int64 __fastcall nghttp3_qpack_encoder_dtable_static_add(__int64 a1, unsigned __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v7; // x22
  char *v9; // [xsp+8h] [xbp-38h] BYREF
  __int64 v10; // [xsp+10h] [xbp-30h] BYREF
  int v11; // [xsp+18h] [xbp-28h]
  char v12; // [xsp+1Ch] [xbp-24h]

  v7 = nghttp3_rcbuf_new2(&v10, *(_QWORD *)(a3 + 8), *(_QWORD *)(a3 + 24), *(_QWORD *)(a1 + 48));
  if ( !(_DWORD)v7 )
  {
    if ( a2 >= 0x63 )
      sub_100526C50();
    v9 = (char *)&unk_1007FF3D8 + 72 * a2;
    v11 = *((_DWORD *)v9 + 16);
    v12 = 0;
    v7 = nghttp3_qpack_context_dtable_add(a1, &v9, a1 + 112, a4);
    nghttp3_rcbuf_decref(v10);
  }
  return v7;
}
