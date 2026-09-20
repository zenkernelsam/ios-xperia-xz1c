// -[DLWTLSBackend takeProxyDataWithBytes:length:] @ 0x1000d8ba4 size=0x78
unsigned __int64 __cdecl -[DLWTLSBackend takeProxyDataWithBytes:length:](
        DLWTLSBackend *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  __int64 v6; // x21
  unsigned __int64 *v8; // [xsp+8h] [xbp-28h] BYREF

  v8 = 0;
  v6 = sub_10035BAE8(self->ossl->var0);
  sub_1002A3C94(v6, &v8);
  if ( *v8 < a4 )
    a4 = *v8;
  sub_1002A2FF4(v6, a3, a4);
  return a4;
}