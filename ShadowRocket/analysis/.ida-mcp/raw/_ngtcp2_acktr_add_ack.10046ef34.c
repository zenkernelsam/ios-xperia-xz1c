// _ngtcp2_acktr_add_ack @ 0x10046ef34
_QWORD *__fastcall ngtcp2_acktr_add_ack(__int64 a1, __int64 a2, __int64 a3)
{
  _QWORD *result; // x0

  result = (_QWORD *)ngtcp2_ringbuf_push_front();
  *result = a3;
  result[1] = a2;
  return result;
}
