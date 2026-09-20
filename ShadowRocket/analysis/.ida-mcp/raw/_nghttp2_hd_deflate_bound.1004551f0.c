// _nghttp2_hd_deflate_bound @ 0x1004551f0
__int64 __fastcall nghttp2_hd_deflate_bound(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  _QWORD *v4; // x8

  result = 12 * a3 + 12;
  if ( a3 )
  {
    v4 = (_QWORD *)(a2 + 24);
    do
    {
      result += *(v4 - 1) + *v4;
      v4 += 5;
      --a3;
    }
    while ( a3 );
  }
  return result;
}
