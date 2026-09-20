// _ngtcp2_rob_data_buffered @ 0x1004945cc
bool __fastcall ngtcp2_rob_data_buffered(__int64 a1)
{
  return ngtcp2_ksl_len(a1 + 128) != 0;
}
