// _nghttp3_qpack_decoder_rel2abs @ 0x10046abc4
__int64 __fastcall nghttp3_qpack_decoder_rel2abs(__int64 a1, __int64 a2)
{
  unsigned __int64 v2; // x9
  unsigned __int64 v3; // x8
  unsigned __int64 v5; // x8

  if ( *(_DWORD *)(a2 + 124) )
  {
    v2 = *(_QWORD *)(a1 + 96);
    v3 = *(_QWORD *)(a2 + 88);
    if ( v2 < v3 + 1 )
      return 4294966894LL;
    *(_QWORD *)(a2 + 112) = v2 + ~v3;
    if ( !__CFADD__(v2, ~v3) || v3 >= *(_QWORD *)(a1 + 40) )
      return 4294966894LL;
  }
  else
  {
    v5 = *(_QWORD *)(a2 + 88);
    *(_QWORD *)(a2 + 112) = v5;
    if ( v5 >= 0x63 )
      return 4294966894LL;
  }
  return 0;
}
