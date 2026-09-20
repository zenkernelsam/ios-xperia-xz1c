// -[DLWTLSBackend pendingProxyDataLengthForWrite] @ 0x1000d8b24 size=0x80
unsigned __int64 __cdecl -[DLWTLSBackend pendingProxyDataLengthForWrite](DLWTLSBackend *self, SEL a2)
{
  OpenSSLContext *ossl; // x8
  __int64 v5; // x0
  unsigned __int64 *v6; // [xsp+8h] [xbp-18h] BYREF

  if ( !-[DLWTLSBackend handshaked](self, "handshaked") )
  {
    ossl = self->ossl;
    if ( ossl )
    {
      if ( (unsigned int)sub_10035BF6C(ossl->var0) != 1 )
      {
        v6 = 0;
        v5 = sub_10035BAE8(self->ossl->var0);
        sub_1002A3C94(v5, &v6);
        return *v6;
      }
      -[DLWTLSBackend setHandshaked:](self, "setHandshaked:", 1);
    }
  }
  return 0;
}