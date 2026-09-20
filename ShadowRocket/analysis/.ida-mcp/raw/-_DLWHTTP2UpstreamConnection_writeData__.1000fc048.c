// -[DLWHTTP2UpstreamConnection writeData:] @ 0x1000fc048
void __cdecl -[DLWHTTP2UpstreamConnection writeData:](DLWHTTP2UpstreamConnection *self, SEL a2, id a3)
{
  id v4; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  if ( (void *)-[DLWHTTP2UpstreamConnection state](self, "state") == (void *)4
    && (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)1 )
  {
    v5.receiver = self;
    v5.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
    -[DLWHTTP2UpstreamBase writeData:](&v5, "writeData:", v4);
  }
  objc_release(v4);
}
