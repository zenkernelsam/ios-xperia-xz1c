// _ngtcp2_acktr_init @ 0x10046ebc0
double __fastcall ngtcp2_acktr_init(__int64 a1, __int64 a2, __int64 a3)
{
  ngtcp2_ringbuf_buf_init(a1, 32, 16, a1 + 48, 0);
  ngtcp2_ksl_init(a1 + 560, sub_10046EC4C, sub_10046EC60, 16, a3);
  *(_QWORD *)(a1 + 688) = a2;
  *(_WORD *)(a1 + 776) = 0;
  *(_QWORD *)(a1 + 696) = -1;
  *(_QWORD *)(a1 + 704) = 0;
  *(_QWORD *)(a1 + 712) = -1;
  *(_QWORD *)(a1 + 720) = -1;
  *(_OWORD *)(a1 + 728) = 0u;
  *(_OWORD *)(a1 + 744) = 0u;
  *(_OWORD *)(a1 + 760) = 0u;
  return 0.0;
}
