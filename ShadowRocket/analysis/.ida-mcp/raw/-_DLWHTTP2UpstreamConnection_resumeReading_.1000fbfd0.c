// -[DLWHTTP2UpstreamConnection resumeReading] @ 0x1000fbfd0
void __cdecl -[DLWHTTP2UpstreamConnection resumeReading](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWHTTP2H1Simulator *v3; // x19
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection h1Simulator](self, "h1Simulator"));
    -[DLWHTTP2H1Simulator resumeReading](v3, "resumeReading");
    objc_release(v3);
  }
  else
  {
    v4.receiver = self;
    v4.super_class = (Class)&OBJC_CLASS___DLWHTTP2UpstreamConnection;
    -[DLWHTTP2UpstreamBase resumeReading](&v4, "resumeReading");
  }
}
