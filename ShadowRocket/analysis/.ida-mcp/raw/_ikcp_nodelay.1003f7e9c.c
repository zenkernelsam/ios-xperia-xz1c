// _ikcp_nodelay @ 0x1003f7e9c
__int64 __fastcall ikcp_nodelay(_DWORD *a1, int a2, unsigned int a3, int a4, int a5)
{
  int v5; // w8
  unsigned int v6; // w8

  if ( (a2 & 0x80000000) == 0 )
  {
    a1[27] = a2;
    if ( a2 )
      v5 = 30;
    else
      v5 = 100;
    a1[13] = v5;
  }
  if ( (a3 & 0x80000000) == 0 )
  {
    if ( a3 <= 0xA )
      v6 = 10;
    else
      v6 = a3;
    if ( v6 >= 0x1388 )
      v6 = 5000;
    a1[20] = v6;
  }
  if ( (a4 & 0x80000000) == 0 )
    a1[58] = a4;
  if ( (a5 & 0x80000000) == 0 )
    a1[60] = a5;
  return 0;
}
