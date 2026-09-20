// _tcp_err @ 0x100443d24
__int64 __fastcall tcp_err(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 240) = a2;
  return result;
}
