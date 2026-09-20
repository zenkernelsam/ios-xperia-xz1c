// -[GCDAsyncSocketPreBuffer initWithCapacity:] @ 0x100221da8
GCDAsyncSocketPreBuffer *__cdecl -[GCDAsyncSocketPreBuffer initWithCapacity:](
        GCDAsyncSocketPreBuffer *self,
        SEL a2,
        unsigned __int64 a3)
{
  GCDAsyncSocketPreBuffer *result; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___GCDAsyncSocketPreBuffer;
  result = -[GCDAsyncSocketPreBuffer init](&v5, "init");
  if ( result )
    result->preBufferSize = a3;
  return result;
}
