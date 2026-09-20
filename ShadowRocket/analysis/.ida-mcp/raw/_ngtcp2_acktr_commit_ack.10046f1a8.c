// _ngtcp2_acktr_commit_ack @ 0x10046f1a8
__int64 __fastcall ngtcp2_acktr_commit_ack(__int64 result)
{
  *(_WORD *)(result + 776) &= 0xFEFCu;
  *(_QWORD *)(result + 696) = -1;
  *(_QWORD *)(result + 704) = 0;
  return result;
}
