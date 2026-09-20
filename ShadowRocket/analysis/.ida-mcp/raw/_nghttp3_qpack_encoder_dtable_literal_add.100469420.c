// _nghttp3_qpack_encoder_dtable_literal_add @ 0x100469420
__int64 __fastcall nghttp3_qpack_encoder_dtable_literal_add(__int64 a1, _QWORD *a2, int a3, __int64 a4)
{
  __int64 v8; // x23
  __int64 v9; // x22
  __int64 v11; // [xsp+8h] [xbp-58h] BYREF
  __int64 v12; // [xsp+10h] [xbp-50h] BYREF
  int v13; // [xsp+18h] [xbp-48h]
  char v14; // [xsp+1Ch] [xbp-44h]

  v8 = *(_QWORD *)(a1 + 48);
  v9 = nghttp3_rcbuf_new2(&v11, *a2, a2[2], v8);
  if ( !(_DWORD)v9 )
  {
    v9 = nghttp3_rcbuf_new2(&v12, a2[1], a2[3], v8);
    if ( !(_DWORD)v9 )
    {
      v13 = a3;
      v14 = 0;
      v9 = nghttp3_qpack_context_dtable_add(a1, &v11, a1 + 112, a4);
      nghttp3_rcbuf_decref(v12);
    }
    nghttp3_rcbuf_decref(v11);
  }
  return v9;
}
