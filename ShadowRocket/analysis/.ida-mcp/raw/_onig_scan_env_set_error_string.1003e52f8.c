// _onig_scan_env_set_error_string @ 0x1003e52f8
__int64 __fastcall onig_scan_env_set_error_string(__int64 result, __int64 a2, __int64 a3, __int64 a4)
{
  *(_QWORD *)(result + 56) = a3;
  *(_QWORD *)(result + 64) = a4;
  return result;
}
