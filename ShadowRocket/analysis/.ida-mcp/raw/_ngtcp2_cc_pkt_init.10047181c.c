// _ngtcp2_cc_pkt_init @ 0x10047181c
__int64 __fastcall ngtcp2_cc_pkt_init(
        __int64 result,
        __int64 a2,
        __int64 a3,
        int a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        int a8)
{
  *(_QWORD *)result = a2;
  *(_QWORD *)(result + 8) = a3;
  *(_DWORD *)(result + 16) = a4;
  *(_QWORD *)(result + 24) = a5;
  *(_QWORD *)(result + 32) = a6;
  *(_QWORD *)(result + 40) = a7;
  *(_DWORD *)(result + 48) = a8;
  return result;
}
