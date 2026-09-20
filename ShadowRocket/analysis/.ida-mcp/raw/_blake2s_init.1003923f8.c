// _blake2s_init @ 0x1003923f8
__int64 __fastcall blake2s_init(__int64 a1, __int64 a2, __int64 a3, unsigned __int64 a4)
{
  __int64 result; // x0

  result = 0xFFFFFFFFLL;
  if ( (unsigned __int64)(a2 - 33) >= 0xFFFFFFFFFFFFFFE0LL && a4 <= 0x20 )
  {
    *(_OWORD *)(a1 + 64) = xmmword_10060AC20;
    *(_OWORD *)(a1 + 80) = xmmword_10060AC30;
    *(_DWORD *)(a1 + 64) = (a2 | ((_DWORD)a4 << 8)) ^ 0x6B08E667;
    *(_QWORD *)(a1 + 96) = 0;
    *(_QWORD *)(a1 + 104) = 0;
    *(_QWORD *)(a1 + 112) = a2;
    bzero((void *)(a1 + a4), 64 - a4);
    if ( a4 )
    {
      blake2s_update(a1, a3, a4);
      *(_QWORD *)(a1 + 104) = 64;
    }
    return 0;
  }
  return result;
}
