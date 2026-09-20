// _ngtcp2_vec_len @ 0x100499774
__int64 __fastcall ngtcp2_vec_len(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 *v4; // x8
  __int64 v5; // t1

  if ( !a2 )
    return 0;
  result = 0;
  v4 = (__int64 *)(a1 + 8);
  do
  {
    v5 = *v4;
    v4 += 2;
    result += v5;
    --a2;
  }
  while ( a2 );
  return result;
}
