// _ngtcp2_vec_len_varint @ 0x1004997a0
__int64 __fastcall ngtcp2_vec_len_varint(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  unsigned __int64 *v4; // x8
  unsigned __int64 v5; // x10
  unsigned __int64 v6; // t1

  if ( !a2 )
    return 0;
  result = 0;
  v4 = (unsigned __int64 *)(a1 + 8);
  while ( 1 )
  {
    v6 = *v4;
    v4 += 2;
    v5 = v6;
    if ( v6 > 0x3FFFFFFFFFFFFFFFLL - result )
      break;
    result += v5;
    if ( !--a2 )
      return result;
  }
  return -1;
}
