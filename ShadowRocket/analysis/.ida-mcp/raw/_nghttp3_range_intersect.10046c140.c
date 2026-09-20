// _nghttp3_range_intersect @ 0x10046c140
unsigned __int64 __fastcall nghttp3_range_intersect(unsigned __int64 *a1, unsigned __int64 *a2)
{
  unsigned __int64 v2; // x8
  unsigned __int64 v3; // x9

  v2 = *a1;
  v3 = a1[1];
  if ( *a1 <= *a2 )
    v2 = *a2;
  if ( v3 >= a2[1] )
    v3 = a2[1];
  if ( v2 >= v3 )
    return 0;
  else
    return v2;
}
