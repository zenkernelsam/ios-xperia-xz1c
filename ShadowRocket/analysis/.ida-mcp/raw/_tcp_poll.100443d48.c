// _tcp_poll @ 0x100443d48
__int64 __fastcall tcp_poll(__int64 result, __int64 a2, char a3)
{
  if ( result )
  {
    *(_QWORD *)(result + 232) = a2;
    *(_BYTE *)(result + 85) = a3;
  }
  return result;
}
