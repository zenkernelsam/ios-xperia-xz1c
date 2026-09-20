// _ngtcp2_addr_init @ 0x10046f498
__int64 __fastcall ngtcp2_addr_init(__int64 result, __int64 a2, int a3)
{
  *(_QWORD *)result = a2;
  *(_DWORD *)(result + 8) = a3;
  return result;
}
