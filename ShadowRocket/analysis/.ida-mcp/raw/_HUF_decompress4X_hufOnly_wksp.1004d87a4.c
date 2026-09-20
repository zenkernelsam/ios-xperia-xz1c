// _HUF_decompress4X_hufOnly_wksp @ 0x1004d87a4
unsigned __int64 __fastcall HUF_decompress4X_hufOnly_wksp(
        int *a1,
        __int64 a2,
        unsigned __int64 a3,
        char *a4,
        unsigned __int64 a5,
        _OWORD *a6,
        unsigned __int64 a7,
        __int64 a8)
{
  unsigned __int64 result; // x0

  if ( !a3 )
    return -70;
  if ( !a5 )
    return -20;
  if ( HUF_selectDecoder(a3, a5) )
  {
    result = HUF_readDTableX2_wksp(a1, a4, a5, a6, a7);
    if ( result > 0xFFFFFFFFFFFFFF88LL )
      return result;
    if ( a5 > result )
      return sub_1004D52F8(a2, a3, &a4[result], a5 - result, a1, a8);
  }
  else
  {
    result = HUF_readDTableX1_wksp(a1, a4, a5, a6, a7);
    if ( result > 0xFFFFFFFFFFFFFF88LL )
      return result;
    if ( a5 > result )
      return sub_1004D7384(a2, a3, &a4[result], a5 - result, a1, a8);
  }
  return -72;
}
