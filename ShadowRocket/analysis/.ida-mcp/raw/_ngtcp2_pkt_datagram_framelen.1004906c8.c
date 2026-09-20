// _ngtcp2_pkt_datagram_framelen @ 0x1004906c8
__int64 __fastcall ngtcp2_pkt_datagram_framelen(unsigned __int64 a1, __int64 a2)
{
  return a1 + ngtcp2_put_uvarintlen(a1, a2) + 1;
}
