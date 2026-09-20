// _tailscale_client_get_advertised_endpoints @ 0x1003a7810
__int64 __fastcall tailscale_client_get_advertised_endpoints(__int64 a1, __int64 a2, _BYTE *a3, int a4)
{
  __int64 result; // x0
  _BYTE *v6; // x9
  int v7; // w10
  __int128 *v8; // x8
  __int64 v9; // x10
  _BYTE *v10; // x11
  __int128 v11; // q0
  __int128 v12; // q1
  __int128 v13; // q3
  __int128 v14; // q0
  __int128 v15; // q1
  __int128 v16; // q2

  result = 0;
  if ( a1 && a2 && a4 >= 1 )
  {
    if ( (*(_BYTE *)(a1 + 542871) & 1) != 0 )
    {
      return 0;
    }
    else
    {
      v6 = (_BYTE *)(a1 + 538584);
      v7 = *(_DWORD *)(a1 + 538600);
      if ( v7 >= a4 )
        result = (unsigned int)a4;
      else
        result = (unsigned int)v7;
      if ( (int)result >= 1 )
      {
        v8 = (__int128 *)(a1 + 536664);
        v9 = result;
        v10 = a3;
        do
        {
          v11 = *v8;
          v12 = v8[1];
          v13 = v8[3];
          *(_OWORD *)(a2 + 32) = v8[2];
          *(_OWORD *)(a2 + 48) = v13;
          *(_OWORD *)a2 = v11;
          *(_OWORD *)(a2 + 16) = v12;
          v14 = v8[4];
          v15 = v8[5];
          v16 = v8[6];
          *(_QWORD *)(a2 + 112) = *((_QWORD *)v8 + 14);
          *(_OWORD *)(a2 + 80) = v15;
          *(_OWORD *)(a2 + 96) = v16;
          *(_OWORD *)(a2 + 64) = v14;
          if ( a3 )
            *v10 = *v6;
          ++v10;
          ++v6;
          v8 = (__int128 *)((char *)v8 + 120);
          a2 += 120;
          --v9;
        }
        while ( v9 );
      }
    }
  }
  return result;
}
