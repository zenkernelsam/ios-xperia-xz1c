// _ikcp_create @ 0x1003f6720
char *__fastcall ikcp_create(int a1, __int64 a2)
{
  char *v4; // x0
  char *v5; // x19
  void *v6; // x0

  if ( off_1008032A8 )
    v4 = (char *)off_1008032A8(272);
  else
    v4 = (char *)malloc(0x110u);
  v5 = v4;
  if ( v4 )
  {
    *(_DWORD *)v4 = a1;
    *((_QWORD *)v4 + 27) = a2;
    *((_DWORD *)v4 + 29) = 0;
    *((_DWORD *)v4 + 30) = 0;
    *((_DWORD *)v4 + 8) = 0;
    *((_OWORD *)v4 + 1) = 0u;
    *(_OWORD *)(v4 + 56) = xmmword_100659B90;
    *((_DWORD *)v4 + 32) = 0;
    *((_DWORD *)v4 + 18) = 0;
    *(_QWORD *)(v4 + 4) = 0x56000000578LL;
    *((_DWORD *)v4 + 61) = 0;
    if ( off_1008032A8 )
      v6 = (void *)off_1008032A8(4272);
    else
      v6 = malloc(0x10B0u);
    *((_QWORD *)v5 + 28) = v6;
    if ( v6 )
    {
      *((_QWORD *)v5 + 17) = v5 + 136;
      *((_QWORD *)v5 + 18) = v5 + 136;
      *((_QWORD *)v5 + 19) = v5 + 152;
      *((_QWORD *)v5 + 20) = v5 + 152;
      *((_QWORD *)v5 + 21) = v5 + 168;
      *((_QWORD *)v5 + 22) = v5 + 168;
      *((_QWORD *)v5 + 23) = v5 + 184;
      *((_QWORD *)v5 + 24) = v5 + 184;
      *((_DWORD *)v5 + 3) = 0;
      *(_QWORD *)(v5 + 100) = 0;
      *(_QWORD *)(v5 + 92) = 0;
      *(_OWORD *)(v5 + 200) = 0u;
      *((_DWORD *)v5 + 13) = 100;
      *((_DWORD *)v5 + 27) = 0;
      *((_DWORD *)v5 + 28) = 0;
      *((_DWORD *)v5 + 62) = 0;
      *(_OWORD *)(v5 + 36) = xmmword_100659BA0;
      *((_QWORD *)v5 + 29) = 0x500000000LL;
      *((_DWORD *)v5 + 60) = 0;
      *(_OWORD *)(v5 + 76) = xmmword_100659BB0;
      *((_DWORD *)v5 + 31) = 20;
      *((_QWORD *)v5 + 32) = 0;
      *((_QWORD *)v5 + 33) = 0;
    }
    else
    {
      if ( off_1008032B0 )
        off_1008032B0(v5);
      else
        free(v5);
      return 0;
    }
  }
  return v5;
}
