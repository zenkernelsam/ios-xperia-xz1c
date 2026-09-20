// _tcp_alloc @ 0x100443a7c
double __fastcall tcp_alloc(__int64 a1)
{
  _QWORD *v2; // x0
  __int64 v3; // x0
  __int64 v4; // x21
  __int16 v5; // w8
  __int64 v6; // x8
  unsigned int v7; // w9
  __int64 v8; // x0
  unsigned int v9; // w11
  double result; // d0

  v2 = memp_malloc(0);
  if ( v2 )
    goto LABEL_19;
  v3 = tcp_active_pcbs;
  if ( tcp_active_pcbs )
  {
    do
    {
      v4 = *(_QWORD *)(v3 + 56);
      v5 = *(_WORD *)(v3 + 82);
      if ( (v5 & 8) != 0 )
      {
        *(_WORD *)(v3 + 82) = v5 & 0xFFF7;
        sub_100443824(v3);
      }
      v3 = v4;
    }
    while ( v4 );
  }
  v6 = tcp_tw_pcbs;
  if ( tcp_tw_pcbs )
  {
    v7 = 0;
    v8 = 0;
    do
    {
      v9 = tcp_ticks - *(_DWORD *)(v6 + 88);
      if ( v9 >= v7 )
        v8 = v6;
      if ( v9 > v7 )
        v7 = tcp_ticks - *(_DWORD *)(v6 + 88);
      v6 = *(_QWORD *)(v6 + 56);
    }
    while ( v6 );
    if ( v8 )
      tcp_abandon(v8, 1);
  }
  v2 = memp_malloc(0);
  if ( v2
    || (sub_100443BF4(9), (v2 = memp_malloc(0)) != 0)
    || (sub_100443BF4(8), (v2 = memp_malloc(0)) != 0)
    || (sub_100443C4C(a1), (v2 = memp_malloc(0)) != 0) )
  {
LABEL_19:
    *((_OWORD *)v2 + 14) = 0u;
    *((_OWORD *)v2 + 15) = 0u;
    *((_OWORD *)v2 + 12) = 0u;
    *((_OWORD *)v2 + 13) = 0u;
    *((_OWORD *)v2 + 10) = 0u;
    *((_OWORD *)v2 + 11) = 0u;
    *((_OWORD *)v2 + 8) = 0u;
    *((_OWORD *)v2 + 9) = 0u;
    *((_OWORD *)v2 + 6) = 0u;
    *((_OWORD *)v2 + 7) = 0u;
    *((_OWORD *)v2 + 4) = 0u;
    *((_OWORD *)v2 + 5) = 0u;
    *((_OWORD *)v2 + 2) = 0u;
    *((_OWORD *)v2 + 3) = 0u;
    *(_OWORD *)v2 = 0u;
    *((_OWORD *)v2 + 1) = 0u;
    *((_BYTE *)v2 + 76) = a1;
    *((_WORD *)v2 + 78) = -1;
    *((_WORD *)v2 + 49) = -1;
    *((_WORD *)v2 + 48) = -1;
    *((_BYTE *)v2 + 51) = -1;
    *((_WORD *)v2 + 53) = 536;
    *((_WORD *)v2 + 60) = 6;
    *((_WORD *)v2 + 59) = 6;
    *((_WORD *)v2 + 52) = -1;
    *((_WORD *)v2 + 64) = 1;
    *((_DWORD *)v2 + 22) = tcp_ticks;
    *((_BYTE *)v2 + 86) = byte_1008045D8;
    *((_WORD *)v2 + 65) = -1;
    v2[27] = tcp_recv_null;
    *((_DWORD *)v2 + 62) = 7200000;
    return 0.0;
  }
  return result;
}
