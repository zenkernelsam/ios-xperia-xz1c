// _ngtcp2_pkt_decode_retry @ 0x1004902b0
__int64 __fastcall ngtcp2_pkt_decode_retry(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  if ( a3 < 0x11 )
    return 4294967095LL;
  *(_QWORD *)(a1 + 32) = a2;
  *(_QWORD *)(a1 + 40) = a3 - 16;
  ngtcp2_cpymem(a1 + 48, a2 + a3 - 16, 16);
  return 0;
}
