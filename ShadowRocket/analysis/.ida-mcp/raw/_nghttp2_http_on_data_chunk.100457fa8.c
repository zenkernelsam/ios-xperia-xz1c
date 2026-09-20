// _nghttp2_http_on_data_chunk @ 0x100457fa8
__int64 __fastcall nghttp2_http_on_data_chunk(__int64 a1, __int64 a2)
{
  __int64 v2; // x8
  __int64 v3; // x9
  int v5; // w8

  v2 = *(_QWORD *)(a1 + 24) + a2;
  *(_QWORD *)(a1 + 24) = v2;
  if ( (*(_BYTE *)(a1 + 113) & 0x40) != 0 )
    return 0xFFFFFFFFLL;
  v3 = *(_QWORD *)(a1 + 16);
  v5 = v3 != -1 && v2 > v3;
  return (unsigned int)(v5 << 31 >> 31);
}
