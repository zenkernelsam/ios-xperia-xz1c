// -[DLWHTTP2UpstreamConnection suspendReading] @ 0x1000fbf58
void __cdecl -[DLWHTTP2UpstreamConnection suspendReading](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWHTTP2H1Simulator *v3; // x19
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection h1Simulator](self, "h1Simulator"));
    -[DLWHTTP2H1Simulator suspendReading](v3, "suspendReading");
    objc_release(v3);
  }
  else
  {
    v4.receiver = self;
    v4.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
    -[DLWHTTP2UpstreamBase suspendReading](&v4, "suspendReading");
  }
}
