// _ngtcp2_strm_require_retransmit_stream_data_blocked @ 0x10049859c
bool __fastcall ngtcp2_strm_require_retransmit_stream_data_blocked(__int64 a1, __int64 a2)
{
  return *(_QWORD *)(a2 + 16) == *(_QWORD *)(a1 + 56) && ((*(_DWORD *)(a1 + 200) >> 1) & 1) == 0;
}
