// _FSE_optimalTableLog_internal @ 0x1004d03b4
__int64 __fastcall FSE_optimalTableLog_internal(unsigned int a1, unsigned int a2, unsigned int a3, int a4)
{
  unsigned int v4; // w8
  unsigned int v5; // w9
  unsigned int v6; // w10
  unsigned int v7; // w10

  v4 = 31 - a4 - __clz(a2 - 1);
  v5 = 32 - __clz(a2);
  v6 = 33 - __clz(a3);
  if ( v5 >= v6 )
    v5 = v6;
  if ( a1 )
    v7 = a1;
  else
    v7 = 11;
  if ( v4 >= v7 )
    v4 = v7;
  if ( v5 > v4 )
    v4 = v5;
  if ( v4 <= 5 )
    v4 = 5;
  if ( v4 >= 0xC )
    return 12;
  else
    return v4;
}
