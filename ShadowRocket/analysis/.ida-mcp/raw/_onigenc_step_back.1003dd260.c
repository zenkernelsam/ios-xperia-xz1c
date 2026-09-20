// _onigenc_step_back @ 0x1003dd260
unsigned __int64 __fastcall onigenc_step_back(__int64 a1, unsigned __int64 a2, unsigned __int64 a3, int a4)
{
  int v6; // w21

  if ( a3 )
  {
    v6 = a4 + 1;
    do
    {
      if ( --v6 < 1 )
        break;
      if ( a3 <= a2 )
        return 0;
      a3 = (*(__int64 (__fastcall **)(unsigned __int64, unsigned __int64))(a1 + 104))(a2, a3 - 1);
    }
    while ( a3 );
  }
  return a3;
}
