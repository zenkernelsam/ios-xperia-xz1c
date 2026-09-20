// _nghttp2_submit_headers @ 0x10045fbfc
__int64 __fastcall nghttp2_submit_headers(__int64 a1, __int64 a2, int a3)
{
  if ( a3 == -1 )
  {
    if ( *(_BYTE *)(a1 + 2739) )
      return 4294966791LL;
  }
  else if ( a3 < 1 )
  {
    return 4294966795LL;
  }
  return sub_10045FA9C();
}
