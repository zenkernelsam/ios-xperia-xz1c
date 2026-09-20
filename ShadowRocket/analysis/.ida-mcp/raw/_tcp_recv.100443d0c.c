// _tcp_recv @ 0x100443d0c
__int64 __fastcall tcp_recv(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 216) = a2;
  return result;
}
