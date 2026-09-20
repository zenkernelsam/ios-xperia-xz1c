// _decContextDefault @ 0x1003bc210
__int64 __fastcall decContextDefault(__int64 a1, int a2)
{
  int v3; // w8
  unsigned __int64 v4; // t2
  __int128 v5; // q0

  *(_OWORD *)a1 = xmmword_10060F190;
  *(_QWORD *)(a1 + 16) = 8927;
  *(_BYTE *)(a1 + 24) = 0;
  HIDWORD(v4) = a2;
  LODWORD(v4) = a2;
  v3 = v4 >> 5;
  if ( v3 > 1 )
  {
    if ( v3 == 2 )
    {
      v5 = xmmword_10060F1B0;
      goto LABEL_10;
    }
    if ( v3 == 4 )
    {
      v5 = xmmword_10060F1A0;
      goto LABEL_10;
    }
    goto LABEL_8;
  }
  if ( v3 )
  {
    if ( v3 == 1 )
    {
      v5 = xmmword_10060F1C0;
LABEL_10:
      *(_OWORD *)a1 = v5;
      *(_DWORD *)(a1 + 16) = 0;
      *(_BYTE *)(a1 + 24) = 1;
      return a1;
    }
LABEL_8:
    *(_DWORD *)(a1 + 20) = 128;
    raise(8);
  }
  return a1;
}
