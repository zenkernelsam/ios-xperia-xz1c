// _nghttp2_ratelim_drain @ 0x100458c90
__int64 __fastcall nghttp2_ratelim_drain(__int64 a1, unsigned __int64 a2)
{
  unsigned __int64 v2; // x9
  bool v3; // cf
  unsigned __int64 v4; // x9

  v2 = *(_QWORD *)(a1 + 16);
  v3 = v2 >= a2;
  v4 = v2 - a2;
  if ( !v3 )
    return 0xFFFFFFFFLL;
  *(_QWORD *)(a1 + 16) = v4;
  return 0;
}
