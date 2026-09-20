// -[MMDB lookupWithBytes:length:] @ 0x100244330
id __cdecl -[MMDB lookupWithBytes:length:](MMDB *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  __int16 v4; // w8
  __CFString *v5; // x0
  __int64 v7; // [xsp+0h] [xbp-20h] BYREF
  __int128 v8; // [xsp+8h] [xbp-18h]
  int v9; // [xsp+18h] [xbp-8h]

  if ( a4 )
  {
    v7 = 0;
    v8 = 0u;
    v9 = 0;
    if ( a4 == 16 )
    {
      v8 = *(_OWORD *)a3;
      if ( !(_DWORD)v8 && *(_QWORD *)((char *)&v8 + 4) == 0xFFFF000000000000LL )
      {
        LOWORD(v7) = 528;
        HIDWORD(v7) = HIDWORD(v8);
LABEL_13:
        v5 = (__CFString *)objc_retainAutoreleasedReturnValue(-[MMDB lookupWithSocketAddress:](self, "lookupWithSocketAddress:", &v7));
        return objc_autoreleaseReturnValue(v5);
      }
      v4 = 7708;
LABEL_12:
      LOWORD(v7) = v4;
      goto LABEL_13;
    }
    if ( a4 == 4 )
    {
      HIDWORD(v7) = *(_DWORD *)a3;
      v4 = 528;
      goto LABEL_12;
    }
    v5 = CFSTR("--");
  }
  else
  {
    v5 = CFSTR("--");
  }
  return objc_autoreleaseReturnValue(v5);
}
