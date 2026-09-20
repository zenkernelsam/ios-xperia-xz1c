// _tcp_sent @ 0x100443d18
__int64 __fastcall tcp_sent(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 208) = a2;
  return result;
}
