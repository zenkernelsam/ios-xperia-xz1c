// _nghttp2_adjust_local_window_size @ 0x100457128
__int64 __fastcall nghttp2_adjust_local_window_size(int *a1, int *a2, int *a3, int *a4)
{
  int v5; // w9
  int v6; // w9
  __int64 result; // x0
  int v8; // w10
  int v9; // w10
  int v10; // w8

  v5 = *a4;
  if ( *a4 < 1 )
  {
    v8 = *a1 + v5;
    if ( v8 >= 0 && *a2 >= (int)(0x80000000 - v5) && *a3 <= v5 + 0x7FFFFFFF )
    {
      *a1 = v8;
      *a2 += *a4;
      *a3 -= *a4;
      *a4 = 0;
      return 0;
    }
    return 4294966772LL;
  }
  v6 = (*a2 & ~(*a2 >> 31)) - v5;
  if ( v6 >= 0 )
  {
    *a2 = v6;
    return 0;
  }
  v9 = *a1;
  if ( *a1 > v6 + 0x7FFFFFFF )
    return 4294966772LL;
  result = 0;
  *a1 = v9 - v6;
  if ( *a3 >= -v6 )
    v10 = -v6;
  else
    v10 = *a3;
  *a3 -= v10;
  *a2 = (*a2 & (*a2 >> 31)) + v10;
  *a4 -= v10;
  return result;
}
