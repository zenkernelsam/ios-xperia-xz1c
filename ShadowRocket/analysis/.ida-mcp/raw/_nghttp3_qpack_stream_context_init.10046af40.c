// _nghttp3_qpack_stream_context_init @ 0x10046af40
double __fastcall nghttp3_qpack_stream_context_init(__int64 a1, __int64 a2, __int64 a3)
{
  *(_QWORD *)(a1 + 72) = 0;
  *(_QWORD *)(a1 + 80) = 0;
  nghttp3_buf_init((_OWORD *)(a1 + 8));
  nghttp3_buf_init((_OWORD *)(a1 + 40));
  *(_OWORD *)(a1 + 88) = 0u;
  *(_OWORD *)(a1 + 116) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  *(_QWORD *)(a1 + 96) = 8;
  *(_QWORD *)(a1 + 160) = 0;
  *(_QWORD *)(a1 + 168) = 0;
  *(_QWORD *)(a1 + 136) = a3;
  *(_QWORD *)(a1 + 144) = a2;
  *(_DWORD *)(a1 + 176) = 0;
  *(_QWORD *)(a1 + 152) = 0;
  return 0.0;
}
