// _nghttp3_qpack_decoder_dtable_indexed_add @ 0x10046ad50
__int64 __fastcall nghttp3_qpack_decoder_dtable_indexed_add(__int64 a1)
{
  if ( *(_DWORD *)(a1 + 244) )
    return nghttp3_qpack_decoder_dtable_dynamic_add();
  else
    return nghttp3_qpack_decoder_dtable_static_add();
}
