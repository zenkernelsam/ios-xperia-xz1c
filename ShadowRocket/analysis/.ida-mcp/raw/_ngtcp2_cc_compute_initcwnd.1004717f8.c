// _ngtcp2_cc_compute_initcwnd @ 0x1004717f8
__int64 __fastcall ngtcp2_cc_compute_initcwnd(__int64 a1)
{
  unsigned __int64 v1; // x8

  v1 = 2 * a1;
  if ( (unsigned __int64)(2 * a1) <= 0x3980 )
    v1 = 14720;
  if ( 10 * a1 >= v1 )
    return v1;
  else
    return 10 * a1;
}
