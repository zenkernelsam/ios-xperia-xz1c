// -[DLWHTTP2UpstreamConnection sendConnectionPreface] @ 0x1000fc7f8
void __cdecl -[DLWHTTP2UpstreamConnection sendConnectionPreface](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWHTTP2FrameCodec *v3; // x19

  -[DLWHTTP2UpstreamConnection setNeedsConnectionPreface:](self, "setNeedsConnectionPreface:", 0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection codec](self, "codec"));
  -[DLWHTTP2FrameCodec sendConnectionPrefaceWithSettings:](v3, "sendConnectionPrefaceWithSettings:", 0);
  objc_release(v3);
}
