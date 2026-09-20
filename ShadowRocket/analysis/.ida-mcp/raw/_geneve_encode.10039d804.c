// _geneve_encode @ 0x10039d804
__int64 __fastcall geneve_encode(_BYTE *a1, unsigned __int64 a2, __int16 a3, unsigned int a4, int a5)
{
  bool v5; // cc
  bool v6; // zf
  __int64 v7; // x8
  char v8; // w9

  if ( a1 )
    v5 = a2 > 7;
  else
    v5 = 0;
  v6 = v5 && HIBYTE(a4) == 0;
  v7 = v6;
  if ( v6 )
  {
    *a1 = 0;
    if ( a5 )
      v8 = 0x80;
    else
      v8 = 0;
    a1[1] = v8;
    a1[2] = HIBYTE(a3);
    a1[3] = a3;
    a1[4] = BYTE2(a4);
    a1[5] = BYTE1(a4);
    a1[6] = a4;
    a1[7] = 0;
  }
  return v7;
}
