// -[GCDSSLSessionCache dealloc] @ 0x1002326b0 size=0x70
void __cdecl -[GCDSSLSessionCache dealloc](GCDSSLSessionCache *self, SEL a2)
{
  ssl_ctx_st *server; // x0
  __CFDictionary *clientContexts; // x0
  bio_method_st *biom; // x0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  server = self->server;
  if ( server )
  {
    sub_10035A4A0(server, a2);
    self->server = 0;
  }
  clientContexts = self->clientContexts;
  if ( clientContexts )
  {
    CFRelease(clientContexts);
    self->clientContexts = 0;
  }
  biom = self->biom;
  if ( biom )
  {
    sub_10026B600(biom, a2);
    self->biom = 0;
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___GCDSSLSessionCache;
  -[GCDSSLSessionCache dealloc](&v6, "dealloc");
}