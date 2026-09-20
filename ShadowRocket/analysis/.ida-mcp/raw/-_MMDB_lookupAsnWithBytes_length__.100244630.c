// -[MMDB lookupAsnWithBytes:length:] @ 0x100244630
unsigned int __cdecl -[MMDB lookupAsnWithBytes:length:](MMDB *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  unsigned int v4; // w8
  __int16 v5; // w8
  unsigned int v7; // [xsp+Ch] [xbp-24h] BYREF
  __int64 v8; // [xsp+10h] [xbp-20h] BYREF
  __int128 v9; // [xsp+18h] [xbp-18h]
  int v10; // [xsp+28h] [xbp-8h]

  if ( !a4 )
    return 0;
  v8 = 0;
  v9 = 0u;
  v10 = 0;
  v7 = 0;
  if ( a4 == 16 )
  {
    v9 = *(_OWORD *)a3;
    if ( !(_DWORD)v9 && *(_QWORD *)((char *)&v9 + 4) == 0xFFFF000000000000LL )
    {
      LOWORD(v8) = 528;
      HIDWORD(v8) = HIDWORD(v9);
LABEL_11:
      -[MMDB lookupWithSocketAddress:asn:aso:](self, "lookupWithSocketAddress:asn:aso:", &v8, &v7, 0);
      return v7;
    }
    v5 = 7708;
LABEL_10:
    LOWORD(v8) = v5;
    goto LABEL_11;
  }
  v4 = 0;
  if ( a4 == 4 )
  {
    HIDWORD(v8) = *(_DWORD *)a3;
    v5 = 528;
    goto LABEL_10;
  }
  return v4;
}
