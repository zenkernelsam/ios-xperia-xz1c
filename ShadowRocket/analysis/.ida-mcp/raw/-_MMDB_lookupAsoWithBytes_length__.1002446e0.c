// -[MMDB lookupAsoWithBytes:length:] @ 0x1002446e0
id __cdecl -[MMDB lookupAsoWithBytes:length:](MMDB *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  __CFString *v4; // x8
  const __CFString **v5; // x19
  __CFString *v7; // x19
  const __CFString *v8; // [xsp+8h] [xbp-48h] BYREF
  const __CFString *v9; // [xsp+10h] [xbp-40h] BYREF
  const __CFString *v10; // [xsp+18h] [xbp-38h] BYREF
  __int64 v11; // [xsp+20h] [xbp-30h] BYREF
  __int128 v12; // [xsp+28h] [xbp-28h]
  int v13; // [xsp+38h] [xbp-18h]

  if ( !a4 )
    return objc_autoreleaseReturnValue(&stru_100735290);
  v11 = 0;
  v12 = 0u;
  v13 = 0;
  v4 = &stru_100735290;
  if ( a4 == 16 )
  {
    v12 = *(_OWORD *)a3;
    if ( (_DWORD)v12 || *(_QWORD *)((char *)&v12 + 4) != 0xFFFF000000000000LL )
    {
      LOWORD(v11) = 7708;
      v8 = &stru_100735290;
      v5 = &v8;
    }
    else
    {
      LOWORD(v11) = 528;
      HIDWORD(v11) = HIDWORD(v12);
      v9 = &stru_100735290;
      v5 = &v9;
    }
    goto LABEL_11;
  }
  if ( a4 == 4 )
  {
    HIDWORD(v11) = *(_DWORD *)a3;
    LOWORD(v11) = 528;
    v10 = &stru_100735290;
    v5 = &v10;
LABEL_11:
    -[MMDB lookupWithSocketAddress:asn:aso:](self, "lookupWithSocketAddress:asn:aso:", &v11, 0, v5);
    v7 = objc_retain((id)objc_retain((id)*v5));
    v4 = v7;
    goto LABEL_12;
  }
  v7 = 0;
LABEL_12:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
