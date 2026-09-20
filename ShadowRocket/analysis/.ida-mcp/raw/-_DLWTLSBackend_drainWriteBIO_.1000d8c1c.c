// -[DLWTLSBackend drainWriteBIO] @ 0x1000d8c1c size=0x84
id __cdecl -[DLWTLSBackend drainWriteBIO](DLWTLSBackend *self, SEL a2)
{
  __int64 v2; // x19
  NSData *v3; // x20
  _QWORD *v5; // [xsp+8h] [xbp-18h] BYREF

  v5 = 0;
  v2 = sub_10035BAE8(self->ossl->var0);
  sub_1002A3C94(v2, &v5);
  if ( !v5 || !*v5 )
    return objc_autoreleaseReturnValue(0);
  v3 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v5[1]));
  sub_1002A35A8(v2);
  return objc_autoreleaseReturnValue(v3);
}