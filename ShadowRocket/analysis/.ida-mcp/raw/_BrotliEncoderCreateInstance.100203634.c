// _BrotliEncoderCreateInstance @ 0x100203634
char *__fastcall BrotliEncoderCreateInstance(unsigned __int64 a1, __int64 a2, __int64 a3)
{
  char *v6; // x19
  char *v7; // x0

  if ( a1 | a2 )
  {
    v6 = 0;
    if ( !a1 || !a2 )
      return v6;
    v7 = (char *)((__int64 (__fastcall *)(__int64, __int64))a1)(a3, 5456);
  }
  else
  {
    v7 = (char *)malloc(0x1550u);
  }
  v6 = v7;
  if ( v7 )
  {
    sub_100209BDC(v7 + 128, a1, a2, a3);
    *((_DWORD *)v6 + 7) = 0;
    *(_QWORD *)v6 = 0xB00000000LL;
    *((_DWORD *)v6 + 2) = 22;
    *(_OWORD *)(v6 + 12) = 0u;
    sub_1002080D4(v6 + 80);
    *((_QWORD *)v6 + 7) = 0;
    *((_DWORD *)v6 + 16) = 64;
    *((_QWORD *)v6 + 9) = 67108860;
    *(_WORD *)(v6 + 347) = 0;
    *((_DWORD *)v6 + 1361) = 0;
    *((_QWORD *)v6 + 681) = 0;
    *(_OWORD *)(v6 + 152) = 0u;
    *(_OWORD *)(v6 + 184) = 0u;
    *(_OWORD *)(v6 + 200) = 0u;
    *(_OWORD *)(v6 + 216) = 0u;
    *(_OWORD *)(v6 + 232) = 0u;
    *(_OWORD *)(v6 + 248) = 0u;
    *((_OWORD *)v6 + 22) = 0u;
    *((_OWORD *)v6 + 279) = 0u;
    *((_OWORD *)v6 + 336) = 0u;
    *((_OWORD *)v6 + 337) = 0u;
    *((_OWORD *)v6 + 338) = 0u;
    *(_OWORD *)(v6 + 264) = xmmword_100597410;
    *(_OWORD *)(v6 + 328) = *(_OWORD *)(v6 + 264);
  }
  return v6;
}
