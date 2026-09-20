// -[DLWMasqueSocket fakeIPv4AddressWithHost:port:] @ 0x100031594
id __cdecl -[DLWMasqueSocket fakeIPv4AddressWithHost:port:](
        DLWMasqueSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int16 a4)
{
  _WORD v5[2]; // [xsp+8h] [xbp-18h] BYREF
  __int64 v6; // [xsp+Ch] [xbp-14h] BYREF
  int v7; // [xsp+14h] [xbp-Ch]

  v7 = 0;
  v6 = 0;
  v5[0] = 528;
  v5[1] = __rev16(a4);
  inet_pton(2, a3, &v6);
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v5, 16)));
}
