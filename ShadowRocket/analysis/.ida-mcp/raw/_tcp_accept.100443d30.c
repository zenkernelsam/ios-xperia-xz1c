// _tcp_accept @ 0x100443d30
__int64 __fastcall tcp_accept(__int64 result, __int64 a2)
{
  if ( result )
  {
    if ( *(_DWORD *)(result + 72) == 1 )
      *(_QWORD *)(result + 80) = a2;
  }
  return result;
}
