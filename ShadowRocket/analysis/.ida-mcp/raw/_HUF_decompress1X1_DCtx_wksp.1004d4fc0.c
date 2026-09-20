// _HUF_decompress1X1_DCtx_wksp @ 0x1004d4fc0
unsigned __int64 __fastcall HUF_decompress1X1_DCtx_wksp(
        int *a1,
        __int64 a2,
        __int64 a3,
        char *a4,
        unsigned __int64 a5,
        _DWORD *a6,
        unsigned __int64 a7)
{
  unsigned __int64 result; // x0

  result = HUF_readDTableX1_wksp(a1, a4, a5, a6, a7);
  if ( result <= 0xFFFFFFFFFFFFFF88LL )
  {
    if ( a5 <= result )
      return -72;
    else
      return sub_1004D505C(a2, a3, &a4[result], a5 - result, a1);
  }
  return result;
}
