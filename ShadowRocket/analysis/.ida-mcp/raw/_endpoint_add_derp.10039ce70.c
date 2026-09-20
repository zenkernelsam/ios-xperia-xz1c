// _endpoint_add_derp @ 0x10039ce70
__int64 __fastcall endpoint_add_derp(__int64 result, int a2, __int128 *a3)
{
  int v3; // w8
  __int64 v4; // x9
  __int64 v5; // x11
  _BYTE *v6; // x9
  __int64 v7; // x11
  __int128 v8; // q0

  if ( result )
  {
    v3 = *(_DWORD *)(result + 3944);
    if ( v3 < 1 )
    {
LABEL_11:
      *(_DWORD *)(result + 3944) = v3 + 1;
      v4 = result + 120LL * v3 + 104;
LABEL_13:
      *(_QWORD *)(v4 + 112) = 0;
      *(_OWORD *)(v4 + 80) = 0u;
      *(_OWORD *)(v4 + 96) = 0u;
      *(_OWORD *)(v4 + 48) = 0u;
      *(_OWORD *)(v4 + 64) = 0u;
      *(_OWORD *)(v4 + 16) = 0u;
      *(_OWORD *)(v4 + 32) = 0u;
      *(_OWORD *)v4 = 0u;
      *(_DWORD *)v4 = 3;
      *(_WORD *)(v4 + 8) = a2;
      if ( a3 )
      {
        v8 = *a3;
        *(_OWORD *)(v4 + 26) = a3[1];
        *(_OWORD *)(v4 + 10) = v8;
      }
    }
    else
    {
      v4 = result + 104;
      v5 = *(unsigned int *)(result + 3944);
      while ( *(_DWORD *)v4 != 3 || *(unsigned __int16 *)(v4 + 8) != a2 )
      {
        v4 += 120;
        if ( !--v5 )
        {
          v6 = (_BYTE *)(result + 216);
          v7 = *(unsigned int *)(result + 3944);
          do
          {
            if ( (*v6 & 1) == 0 )
            {
              v4 = (__int64)(v6 - 112);
              goto LABEL_13;
            }
            v6 += 120;
            --v7;
          }
          while ( v7 );
          if ( v3 <= 31 )
            goto LABEL_11;
          return 0;
        }
      }
    }
    result = 1;
    *(_BYTE *)(v4 + 112) = 1;
  }
  return result;
}
