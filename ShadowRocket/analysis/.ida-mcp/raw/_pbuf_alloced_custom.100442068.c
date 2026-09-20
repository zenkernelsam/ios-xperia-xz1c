// _pbuf_alloced_custom @ 0x100442068
__int64 __fastcall pbuf_alloced_custom(unsigned __int16 a1, int a2, char a3, __int64 a4, __int64 a5, unsigned int a6)
{
  unsigned int v6; // w8
  __int64 v7; // x8

  v6 = (a1 + 7) & 0x1FFF8;
  if ( v6 + a2 > a6 )
    return 0;
  v7 = a5 + v6;
  if ( !a5 )
    v7 = 0;
  *(_QWORD *)a4 = 0;
  *(_QWORD *)(a4 + 8) = v7;
  *(_WORD *)(a4 + 16) = a2;
  *(_WORD *)(a4 + 18) = a2;
  *(_BYTE *)(a4 + 20) = a3;
  *(_WORD *)(a4 + 21) = 258;
  *(_BYTE *)(a4 + 23) = 0;
  return a4;
}
