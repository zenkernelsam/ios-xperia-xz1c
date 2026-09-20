// -[DLWHTTP2UpstreamConnection codec:didSendData:] @ 0x1000fc924
void __cdecl -[DLWHTTP2UpstreamConnection codec:didSendData:](DLWHTTP2UpstreamConnection *self, SEL a2, id a3, id a4)
{
  objc_super v4; // [xsp+0h] [xbp-10h] BYREF

  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
  -[DLWHTTP2UpstreamBase writeData:](&v4, "writeData:", a4);
}
