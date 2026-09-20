// _tcp_arg @ 0x100443d00
__int64 __fastcall tcp_arg(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 64) = a2;
  return result;
}
