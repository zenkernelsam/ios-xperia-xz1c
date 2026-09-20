// _nghttp3_qpack_read_state_reset @ 0x100466f98
double __fastcall nghttp3_qpack_read_state_reset(__int64 a1)
{
  *(_QWORD *)(a1 + 72) = 0;
  *(_QWORD *)(a1 + 80) = 0;
  nghttp3_buf_init((_OWORD *)(a1 + 8));
  nghttp3_buf_init((_OWORD *)(a1 + 40));
  *(_OWORD *)(a1 + 116) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  *(_OWORD *)(a1 + 88) = 0u;
  return 0.0;
}
