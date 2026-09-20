// _disco_format_pong @ 0x10039c60c
__int64 __fastcall disco_format_pong(__int64 a1, unsigned __int64 a2, __int64 *a3, _OWORD *a4, unsigned int a5)
{
  __int64 v6; // x8

  if ( a2 < 0x20 )
    return 0;
  *(_WORD *)a1 = 2;
  v6 = *a3;
  *(_DWORD *)(a1 + 10) = *((_DWORD *)a3 + 2);
  *(_QWORD *)(a1 + 2) = v6;
  *(_OWORD *)(a1 + 14) = *a4;
  *(_WORD *)(a1 + 30) = __rev16(a5);
  return 32;
}
