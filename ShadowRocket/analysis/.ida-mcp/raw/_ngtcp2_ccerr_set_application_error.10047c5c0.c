// _ngtcp2_ccerr_set_application_error @ 0x10047c5c0
__int64 __fastcall ngtcp2_ccerr_set_application_error(__int64 result, __int64 a2, __int64 a3, __int64 a4)
{
  *(_DWORD *)result = 1;
  *(_QWORD *)(result + 8) = a2;
  *(_QWORD *)(result + 16) = 0;
  *(_QWORD *)(result + 24) = a3;
  *(_QWORD *)(result + 32) = a4;
  return result;
}
