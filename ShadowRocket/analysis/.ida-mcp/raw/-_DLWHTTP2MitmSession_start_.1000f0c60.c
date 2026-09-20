// -[DLWHTTP2MitmSession start] @ 0x1000f0c60 size=0x6c
void __cdecl -[DLWHTTP2MitmSession start](DLWHTTP2MitmSession *self, SEL a2)
{
  DLWHTTP2FrameCodec *v3; // x19

  -[DLWHTTP2MitmSession setState:](self, "setState:", 1);
  if ( -[DLWHTTP2MitmSession needsConnectionPreface](self, "needsConnectionPreface") )
  {
    -[DLWHTTP2MitmSession setNeedsConnectionPreface:](self, "setNeedsConnectionPreface:", 0);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
    -[DLWHTTP2FrameCodec sendServerSettingsWithMaxStreams:initialWindowSize:](
      v3,
      "sendServerSettingsWithMaxStreams:initialWindowSize:",
      100,
      0xFFFF);
    objc_release(v3);
  }
}