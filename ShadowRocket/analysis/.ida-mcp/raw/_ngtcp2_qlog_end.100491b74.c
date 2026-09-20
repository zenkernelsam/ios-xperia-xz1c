// _ngtcp2_qlog_end @ 0x100491b74
__int64 __fastcall ngtcp2_qlog_end(__int64 result)
{
  if ( *(_QWORD *)result )
    return (*(__int64 (__fastcall **)(_QWORD, __int64, const char *, _QWORD))result)(*(_QWORD *)(result + 56), 1, "", 0);
  return result;
}
