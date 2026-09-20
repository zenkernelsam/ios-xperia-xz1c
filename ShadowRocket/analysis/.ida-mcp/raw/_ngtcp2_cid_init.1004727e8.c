// _ngtcp2_cid_init @ 0x1004727e8
unsigned __int64 *__fastcall ngtcp2_cid_init(unsigned __int64 *result, __int64 a2, unsigned __int64 a3)
{
  if ( a3 >= 0x15 )
    sub_100527AD8(result, a2);
  *result = a3;
  if ( a3 )
    return (unsigned __int64 *)ngtcp2_cpymem(result + 1, a2, a3);
  return result;
}
