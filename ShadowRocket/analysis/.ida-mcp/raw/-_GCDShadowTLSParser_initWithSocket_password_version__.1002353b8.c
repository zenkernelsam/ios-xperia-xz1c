// -[GCDShadowTLSParser initWithSocket:password:version:] @ 0x1002353b8
GCDShadowTLSParser *__cdecl -[GCDShadowTLSParser initWithSocket:password:version:](
        GCDShadowTLSParser *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int8 a5)
{
  int v5; // w22
  GCDAsyncSocket *v8; // x19
  id v9; // x20
  GCDShadowTLSParser *v10; // x0
  GCDShadowTLSParser *v11; // x21
  GCDAsyncSocketPreBuffer *v12; // x0
  GCDAsyncSocketPreBuffer *preBuffer; // x8
  const char *v14; // x22
  size_t v15; // x0
  objc_super v17; // [xsp+0h] [xbp-40h] BYREF

  v5 = a5;
  v8 = (GCDAsyncSocket *)objc_retain(a3);
  v9 = objc_retain(a4);
  v17.receiver = self;
  v17.super_class = (Class)&OBJC_CLASS___GCDShadowTLSParser;
  v10 = -[GCDShadowTLSParser init](&v17, "init");
  v11 = v10;
  if ( v10 )
  {
    v10->ssl_header[9] = 23;
    *(_WORD *)&v10->ssl_record.type = 771;
    v10->_socket = v8;
    v10->_version = v5;
    objc_storeStrong((id *)&v10->_password, a4);
    if ( v5 == 3 )
    {
      v12 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
              objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
              "initWithCapacity:",
              4096);
      preBuffer = v11->preBuffer;
      v11->preBuffer = v12;
      objc_release(preBuffer);
      v11->hmac = (shadowtls_hamc_s *)calloc(1u, 0x19Cu);
    }
    else
    {
      v11->hmac = (shadowtls_hamc_s *)calloc(1u, 0xA8u);
      v14 = (const char *)objc_msgSend(objc_retainAutorelease(v9), "UTF8String");
      v15 = strlen(v14);
      hmac_sha1_init(&v11->hmac->var1, v14, v15);
    }
  }
  objc_release(v9);
  objc_release(v8);
  return v11;
}
