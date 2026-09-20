// _nghttp3_http_on_data_chunk @ 0x1004654dc
__int64 __fastcall nghttp3_http_on_data_chunk(__int64 a1, __int64 a2)
{
  __int64 v3; // x9
  __int64 result; // x0
  __int64 v5; // x8

  v3 = *(_QWORD *)(a1 + 616) + a2;
  *(_QWORD *)(a1 + 616) = v3;
  result = 4294967189LL;
  if ( (*(_BYTE *)(a1 + 637) & 0x20) == 0 )
  {
    v5 = *(_QWORD *)(a1 + 608);
    if ( v3 <= v5 || v5 == -1 )
      return 0;
    else
      return 4294967189LL;
  }
  return result;
}
