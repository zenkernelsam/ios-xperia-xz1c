// _ngtcp2_pkt_chain_del @ 0x10048de00
__int64 __fastcall ngtcp2_pkt_chain_del(__int64 a1, __int64 a2)
{
  return ngtcp2_mem_free(a2, a1);
}
