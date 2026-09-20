// _nghttp3_qpack_stream_context_reset @ 0x10046afd0
double __fastcall nghttp3_qpack_stream_context_reset(__int64 a1)
{
  __int64 v2; // x20
  __int64 v3; // x21

  v3 = *(_QWORD *)(a1 + 136);
  v2 = *(_QWORD *)(a1 + 144);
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
  *(_QWORD *)(a1 + 136) = v3;
  *(_QWORD *)(a1 + 144) = v2;
  *(_DWORD *)(a1 + 176) = 0;
  *(_QWORD *)(a1 + 152) = 0;
  return 0.0;
}
