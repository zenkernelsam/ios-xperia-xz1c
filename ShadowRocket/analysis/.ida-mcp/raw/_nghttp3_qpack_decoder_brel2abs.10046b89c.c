// _nghttp3_qpack_decoder_brel2abs @ 0x10046b89c
__int64 __fastcall nghttp3_qpack_decoder_brel2abs(__int64 a1, __int64 a2)
{
  unsigned __int64 v2; // x8
  __int64 v3; // x9
  unsigned __int64 v4; // x10
  unsigned __int64 v5; // x11
  unsigned __int64 v7; // x8

  if ( *(_DWORD *)(a2 + 124) )
  {
    v2 = *(_QWORD *)(a2 + 160);
    v3 = *(_QWORD *)(a2 + 88);
    if ( v2 < v3 + 1 )
      return 4294966895LL;
    v4 = v2 + ~v3;
    *(_QWORD *)(a2 + 112) = v4;
    if ( v4 >= *(_QWORD *)(a2 + 152) )
      return 4294966895LL;
    v5 = *(_QWORD *)(a1 + 96);
    if ( v4 >= v5 || v5 + v3 - v2 >= *(_QWORD *)(a1 + 40) )
      return 4294966895LL;
  }
  else
  {
    v7 = *(_QWORD *)(a2 + 88);
    *(_QWORD *)(a2 + 112) = v7;
    if ( v7 >= 0x63 )
      return 4294966895LL;
  }
  return 0;
}
