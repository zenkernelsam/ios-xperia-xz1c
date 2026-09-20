// _endpoint_add_ipv6 @ 0x10039cd8c
__int64 __fastcall endpoint_add_ipv6(__int64 a1, __int64 a2, int a3, int a4)
{
  __int64 v4; // x8
  int v5; // w8
  __int64 v6; // x10
  __int64 v7; // x11
  bool v8; // zf
  _BYTE *v9; // x10
  __int64 v10; // x11

  v4 = 0;
  if ( a1 && a2 )
  {
    v5 = *(_DWORD *)(a1 + 3944);
    if ( v5 < 1 )
    {
LABEL_17:
      *(_DWORD *)(a1 + 3944) = v5 + 1;
      v6 = a1 + 120LL * v5 + 104;
LABEL_19:
      *(_QWORD *)(v6 + 112) = 0;
      *(_OWORD *)(v6 + 80) = 0u;
      *(_OWORD *)(v6 + 96) = 0u;
      *(_OWORD *)(v6 + 48) = 0u;
      *(_OWORD *)(v6 + 64) = 0u;
      *(_OWORD *)(v6 + 16) = 0u;
      *(_OWORD *)(v6 + 32) = 0u;
      *(_OWORD *)v6 = 0u;
      *(_DWORD *)v6 = 2;
      *(_OWORD *)(v6 + 8) = *(_OWORD *)a2;
      *(_WORD *)(v6 + 24) = a3;
      *(_DWORD *)(v6 + 28) = a4;
    }
    else
    {
      v6 = a1 + 104;
      v7 = *(unsigned int *)(a1 + 3944);
      while ( 1 )
      {
        if ( *(_DWORD *)v6 == 2 )
        {
          v8 = *(_QWORD *)(v6 + 8) == *(_QWORD *)a2 && *(_QWORD *)(v6 + 16) == *(_QWORD *)(a2 + 8);
          if ( v8 && *(unsigned __int16 *)(v6 + 24) == a3 )
            break;
        }
        v6 += 120;
        if ( !--v7 )
        {
          v9 = (_BYTE *)(a1 + 216);
          v10 = *(unsigned int *)(a1 + 3944);
          do
          {
            if ( (*v9 & 1) == 0 )
            {
              v6 = (__int64)(v9 - 112);
              goto LABEL_19;
            }
            v9 += 120;
            --v10;
          }
          while ( v10 );
          if ( v5 <= 31 )
            goto LABEL_17;
          return 0;
        }
      }
    }
    v4 = 1;
    *(_BYTE *)(v6 + 112) = 1;
  }
  return v4;
}
