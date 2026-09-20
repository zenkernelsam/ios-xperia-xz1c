// _ngtcp2_ringbuf_full @ 0x100493e5c
bool __fastcall ngtcp2_ringbuf_full(__int64 a1)
{
  return *(_QWORD *)(a1 + 40) == *(_QWORD *)(a1 + 16) + 1LL;
}
