// -[DLWHTTPSession dealloc] @ 0x1001baee0 size=0x7c
void __cdecl -[DLWHTTPSession dealloc](DLWHTTPSession *self, SEL a2)
{
  $9592BBB71E94C00E471CE818D902B353 *cachedHeaders; // x0
  char *cachedHeaderBuffer; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  self->cachedHeadersCount = 0;
  cachedHeaders = self->cachedHeaders;
  if ( cachedHeaders )
  {
    free(cachedHeaders);
    self->cachedHeaders = 0;
  }
  cachedHeaderBuffer = self->cachedHeaderBuffer;
  if ( cachedHeaderBuffer )
  {
    free(cachedHeaderBuffer);
    self->cachedHeaderBuffer = 0;
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWHTTPSession;
  -[DLWMuxSession dealloc](&v5, "dealloc");
}