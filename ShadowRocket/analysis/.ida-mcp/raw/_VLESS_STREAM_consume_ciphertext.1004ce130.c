// _VLESS_STREAM_consume_ciphertext @ 0x1004ce130
__int64 __fastcall VLESS_STREAM_consume_ciphertext(__int64 a1, unsigned __int64 a2)
{
  unsigned __int64 v3; // x20
  unsigned __int64 v4; // x8
  bool v5; // cc
  unsigned __int64 v6; // x8
  __int64 v7; // x0
  __int64 v8; // x21
  __int64 v9; // x2
  int v10; // w0
  char v12[4096]; // [xsp+8h] [xbp-1038h] BYREF

  if ( a1 )
  {
    v3 = a2;
    if ( a2 )
    {
      v4 = *(_QWORD *)(a1 + 200);
      if ( v4 )
      {
        v5 = v4 > a2;
        v6 = v4 - a2;
        if ( v5 )
        {
          *(_QWORD *)(a1 + 192) = (*(_QWORD *)(a1 + 192) + a2) % *(_QWORD *)(a1 + 208);
          *(_QWORD *)(a1 + 200) = v6;
        }
        else
        {
          *(_QWORD *)(a1 + 192) = 0;
          *(_QWORD *)(a1 + 200) = 0;
          *(_DWORD *)(a1 + 40) &= ~0x4000u;
        }
      }
      else if ( (unsigned int)sub_1004CDFE8(a1) )
      {
        v7 = sub_1004CE038(a1);
        if ( v7 )
        {
          v8 = v7;
          if ( sub_1002A38F4() <= v3 )
          {
            sub_1002A35A8(v8);
          }
          else
          {
            do
            {
              if ( !v3 )
                break;
              v9 = v3 >= 0x1000 ? 4096LL : v3;
              v10 = sub_1002A2FF4(v8, v12, v9);
              v3 -= (unsigned int)v10;
            }
            while ( v10 > 0 );
          }
        }
      }
    }
  }
  return sub_1004CBFD4(a1);
}
