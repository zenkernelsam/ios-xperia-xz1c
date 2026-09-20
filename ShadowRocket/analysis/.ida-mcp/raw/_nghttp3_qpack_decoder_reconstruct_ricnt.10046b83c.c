// _nghttp3_qpack_decoder_reconstruct_ricnt @ 0x10046b83c
__int64 __fastcall nghttp3_qpack_decoder_reconstruct_ricnt(__int64 a1, unsigned __int64 *a2, unsigned __int64 a3)
{
  __int64 v3; // x8
  unsigned __int64 v4; // x9
  unsigned __int64 v5; // x10
  unsigned __int64 v6; // x8
  bool v7; // cc

  if ( a3 )
  {
    v3 = *(_QWORD *)(a1 + 72) >> 5;
    v4 = 2 * v3;
    if ( 2 * v3 < a3 )
      return 4294966895LL;
    v5 = *(_QWORD *)(a1 + 96) + v3;
    v6 = ~(v5 % v4) + a3 + v5;
    if ( v6 > v5 )
    {
      v7 = v6 > v4;
      v6 -= v4;
      if ( !v7 )
        return 4294966895LL;
    }
    if ( !v6 )
      return 4294966895LL;
  }
  else
  {
    v6 = 0;
  }
  *a2 = v6;
  return 0;
}
