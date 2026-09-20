// _magicsock_classify_packet @ 0x10039da10
__int64 __fastcall magicsock_classify_packet(unsigned __int8 *a1, unsigned __int64 a2)
{
  _WORD v5[6]; // [xsp+4h] [xbp-1Ch] BYREF

  if ( !a2 )
    return 0;
  if ( disco_is_packet((__int64)a1, a2) )
    return 3;
  if ( (stun_is_packet(a1, a2) & 1) != 0 )
    return 2;
  if ( (unsigned int)geneve_decode((__int64)a1, a2, (__int64)v5) && (unsigned int)v5[0] - 31249 < 2 )
    return 4;
  return (unsigned int)*a1 - 1 < 4;
}
