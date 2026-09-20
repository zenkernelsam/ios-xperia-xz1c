// _nghttp3_http_on_remote_end_stream @ 0x1004654ac
__int64 __fastcall nghttp3_http_on_remote_end_stream(__int64 a1)
{
  __int64 v1; // x8

  if ( (*(_BYTE *)(a1 + 637) & 0x20) == 0 && ((v1 = *(_QWORD *)(a1 + 608), v1 == -1) || v1 == *(_QWORD *)(a1 + 616)) )
    return 0;
  else
    return 4294967189LL;
}
