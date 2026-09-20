// -[DLWV2raySession kcpSSLRead] @ 0x100143bc0 size=0xdc
void __cdecl -[DLWV2raySession kcpSSLRead](DLWV2raySession *self, SEL a2)
{
  OpenSSLContext *kcpSSLRef; // x0
  int v4; // w20
  NSData *v5; // x21
  __int64 v6; // [xsp+0h] [xbp-1040h] BYREF
  _BYTE v7[4096]; // [xsp+8h] [xbp-1038h] BYREF

  kcpSSLRef = self->kcpSSLRef;
  do
  {
    v4 = OpenSSLRead(kcpSSLRef, (__int64)v7, 4096, &v6);
    if ( v6 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v7));
      -[DLWV2raySession backendReadData:](self, "backendReadData:", v5);
      objc_release(v5);
    }
    if ( v4 )
      break;
    kcpSSLRef = self->kcpSSLRef;
  }
  while ( kcpSSLRef );
}