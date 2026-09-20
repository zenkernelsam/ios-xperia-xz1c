// _ngtcp2_strm_require_retransmit_max_stream_data @ 0x100498570
bool __fastcall ngtcp2_strm_require_retransmit_max_stream_data(__int64 a1, __int64 a2)
{
  return *(_QWORD *)(a2 + 16) == *(_QWORD *)(a1 + 136) && (*(_BYTE *)(a1 + 200) & 0x11) == 0;
}
