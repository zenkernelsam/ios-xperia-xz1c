// _onigenc_step @ 0x1003dd2c8
unsigned __int64 __fastcall onigenc_step(
        int (__fastcall **a1)(unsigned __int64),
        unsigned __int64 a2,
        unsigned __int64 a3,
        int a4)
{
  unsigned int v7; // w22

  if ( a4 >= 1 )
  {
    v7 = a4 + 1;
    do
    {
      a2 += (*a1)(a2);
      --v7;
    }
    while ( v7 > 1 );
  }
  if ( a2 <= a3 )
    return a2;
  else
    return 0;
}
