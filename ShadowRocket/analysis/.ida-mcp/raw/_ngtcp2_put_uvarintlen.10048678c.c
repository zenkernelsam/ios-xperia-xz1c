// _ngtcp2_put_uvarintlen @ 0x10048678c
__int64 __fastcall ngtcp2_put_uvarintlen(unsigned __int64 a1, __int64 a2)
{
  if ( a1 < 0x40 )
    return 1;
  if ( a1 < 0x4000 )
    return 2;
  if ( !(a1 >> 30) )
    return 4;
  if ( a1 >> 62 )
    sub_10052A580(a1, a2);
  return 8;
}
