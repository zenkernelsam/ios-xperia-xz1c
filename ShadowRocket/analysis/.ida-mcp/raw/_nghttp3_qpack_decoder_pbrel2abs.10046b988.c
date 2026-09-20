// _nghttp3_qpack_decoder_pbrel2abs @ 0x10046b988
__int64 __fastcall nghttp3_qpack_decoder_pbrel2abs(__int64 a1, __int64 a2)
{
  unsigned __int64 v2; // x10
  unsigned __int64 v3; // x8
  unsigned __int64 v4; // x9

  if ( !*(_DWORD *)(a2 + 124) )
    sub_100527100(a1, a2);
  v2 = *(_QWORD *)(a2 + 152);
  v3 = *(_QWORD *)(a2 + 160) + *(_QWORD *)(a2 + 88);
  *(_QWORD *)(a2 + 112) = v3;
  if ( v3 >= v2 )
    return 4294966895LL;
  v4 = *(_QWORD *)(a1 + 96);
  if ( v3 >= v4 || v4 + ~v3 >= *(_QWORD *)(a1 + 40) )
    return 4294966895LL;
  else
    return 0;
}
