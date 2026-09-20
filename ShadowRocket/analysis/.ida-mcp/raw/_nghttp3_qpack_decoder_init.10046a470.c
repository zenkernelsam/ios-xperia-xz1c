// _nghttp3_qpack_decoder_init @ 0x10046a470
double __fastcall nghttp3_qpack_decoder_init(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  nghttp3_ringbuf_init(a1, 0, 8);
  *(_QWORD *)(a1 + 48) = a4;
  *(_QWORD *)(a1 + 56) = 0;
  *(_QWORD *)(a1 + 64) = 0;
  *(_QWORD *)(a1 + 72) = a2;
  *(_QWORD *)(a1 + 80) = 0;
  *(_QWORD *)(a1 + 88) = a3;
  *(_QWORD *)(a1 + 96) = 0;
  *(_BYTE *)(a1 + 104) = 0;
  *(_QWORD *)(a1 + 112) = 0;
  *(_QWORD *)(a1 + 192) = 0;
  *(_QWORD *)(a1 + 200) = 0;
  *(_QWORD *)(a1 + 296) = 0;
  *(_QWORD *)(a1 + 304) = 0;
  *(_QWORD *)(a1 + 288) = 0;
  nghttp3_buf_init((_OWORD *)(a1 + 128));
  nghttp3_buf_init((_OWORD *)(a1 + 160));
  *(_OWORD *)(a1 + 236) = 0u;
  *(_OWORD *)(a1 + 208) = 0u;
  *(_OWORD *)(a1 + 224) = 0u;
  return nghttp3_buf_init((_OWORD *)(a1 + 256));
}
