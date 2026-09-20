// _FSE_optimalTableLog @ 0x1004d0420
__int64 __fastcall FSE_optimalTableLog(unsigned int a1, unsigned int a2, unsigned int a3)
{
  unsigned int v3; // w8
  unsigned int v4; // w9
  unsigned int v5; // w10
  unsigned int v6; // w10

  v3 = 29 - __clz(a2 - 1);
  v4 = 32 - __clz(a2);
  v5 = 33 - __clz(a3);
  if ( v4 >= v5 )
    v4 = v5;
  if ( a1 )
    v6 = a1;
  else
    v6 = 11;
  if ( v3 >= v6 )
    v3 = v6;
  if ( v4 > v3 )
    v3 = v4;
  if ( v3 <= 5 )
    v3 = 5;
  if ( v3 >= 0xC )
    return 12;
  else
    return v3;
}
