// _endpoint_add_ipv4 @ 0x10039ccb0
__int64 __fastcall endpoint_add_ipv4(__int64 a1, _DWORD *a2, int a3)
{
  __int64 v3; // x8
  int v4; // w8
  __int64 v5; // x10
  __int64 v6; // x11
  _BYTE *v7; // x10
  __int64 v8; // x11

  v3 = 0;
  if ( a1 && a2 )
  {
    v4 = *(_DWORD *)(a1 + 3944);
    if ( v4 < 1 )
    {
LABEL_13:
      *(_DWORD *)(a1 + 3944) = v4 + 1;
      v5 = a1 + 120LL * v4 + 104;
LABEL_15:
      *(_QWORD *)(v5 + 112) = 0;
      *(_OWORD *)(v5 + 80) = 0u;
      *(_OWORD *)(v5 + 96) = 0u;
      *(_OWORD *)(v5 + 48) = 0u;
      *(_OWORD *)(v5 + 64) = 0u;
      *(_OWORD *)(v5 + 16) = 0u;
      *(_OWORD *)(v5 + 32) = 0u;
      *(_OWORD *)v5 = 0u;
      *(_DWORD *)v5 = 1;
      *(_DWORD *)(v5 + 8) = *a2;
      *(_WORD *)(v5 + 12) = a3;
    }
    else
    {
      v5 = a1 + 104;
      v6 = *(unsigned int *)(a1 + 3944);
      while ( *(_DWORD *)v5 != 1 || *(_DWORD *)(v5 + 8) != *a2 || *(unsigned __int16 *)(v5 + 12) != a3 )
      {
        v5 += 120;
        if ( !--v6 )
        {
          v7 = (_BYTE *)(a1 + 216);
          v8 = *(unsigned int *)(a1 + 3944);
          do
          {
            if ( (*v7 & 1) == 0 )
            {
              v5 = (__int64)(v7 - 112);
              goto LABEL_15;
            }
            v7 += 120;
            --v8;
          }
          while ( v8 );
          if ( v4 <= 31 )
            goto LABEL_13;
          return 0;
        }
      }
    }
    v3 = 1;
    *(_BYTE *)(v5 + 112) = 1;
  }
  return v3;
}
