// _endpoint_pong_recv @ 0x10039d12c
__int64 __fastcall endpoint_pong_recv(__int64 result, unsigned __int64 a2)
{
  __int64 v2; // x8

  if ( result )
  {
    *(_QWORD *)(result + 88) = a2;
    v2 = *(_QWORD *)(result + 80);
    if ( v2 - 1 < a2 )
      *(_DWORD *)(result + 96) = (a2 - v2) / 0x3E8;
    *(_QWORD *)(result + 104) = 0;
    *(_WORD *)(result + 100) = 0;
    *(_BYTE *)(result + 113) = 1;
    ++*(_WORD *)(result + 102);
  }
  return result;
}
