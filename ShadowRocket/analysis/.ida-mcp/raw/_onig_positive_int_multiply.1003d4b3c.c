// _onig_positive_int_multiply @ 0x1003d4b3c
__int64 __fastcall onig_positive_int_multiply(int a1, int a2)
{
  __int64 result; // x0

  result = 0;
  if ( a1 && a2 )
  {
    if ( 0x7FFFFFFF / a2 <= a1 )
      return 0xFFFFFFFFLL;
    else
      return (unsigned int)(a2 * a1);
  }
  return result;
}
