// -[DLWHTTP2UpstreamConnection connectToHost:port:error:] @ 0x1000fbdf8
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHTTP2UpstreamConnection connectToHost:port:error:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5)
{
  __int64 v6; // x20
  id v8; // x22
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v6 = a4;
  v8 = objc_retain(a3);
  -[DLWHTTP2UpstreamConnection setState:](self, "setState:", 1);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
  LOBYTE(a5) = -[DLWHTTP2UpstreamBase connectToHost:port:error:](&v10, "connectToHost:port:error:", v8, v6, a5);
  objc_release(v8);
  return (char)a5;
}
