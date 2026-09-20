// _ngtcp2_acktr_require_active_ack @ 0x10046f1c8
bool __fastcall ngtcp2_acktr_require_active_ack(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  unsigned __int64 v3; // x8
  bool v4; // cf
  unsigned __int64 v5; // x8

  v3 = *(_QWORD *)(a1 + 696);
  v4 = v3 >= ~a2;
  v5 = v3 + a2;
  return !v4 && v5 <= a3;
}
