// _masque_h2_recv_stream @ 0x100448298
__int64 __fastcall masque_h2_recv_stream(__int64 a1, __int64 a2, unsigned __int64 a3, __int64 a4)
{
  __int64 result; // x0
  __int64 v8; // x8
  __int64 v9; // x0
  __int64 v10; // x22
  unsigned __int64 v11; // x23
  __int64 v12; // x2
  int v13; // w0

  if ( !a1 )
    return 4294967294LL;
  result = 4294967294LL;
  if ( a3 )
  {
    if ( a2 )
    {
      v8 = *(_QWORD *)(a1 + 496);
      if ( v8 )
      {
        *(_QWORD *)(a1 + 480) = a4;
        v9 = sub_10035BAC0(v8);
        if ( v9 )
        {
          v10 = v9;
          v11 = 0;
          while ( a3 > v11 )
          {
            if ( a3 - v11 >= 0x7FFFFFFF )
              v12 = 0x7FFFFFFF;
            else
              v12 = a3 - v11;
            v13 = sub_1002A323C(v10, a2 + v11, v12);
            v11 += (unsigned int)v13;
            if ( v13 <= 0 )
              return 4294967292LL;
          }
          return sub_100448048(a1);
        }
        else
        {
          return 4294967292LL;
        }
      }
    }
  }
  return result;
}
