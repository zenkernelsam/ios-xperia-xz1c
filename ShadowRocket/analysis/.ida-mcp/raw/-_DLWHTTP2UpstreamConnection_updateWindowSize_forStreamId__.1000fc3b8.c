// -[DLWHTTP2UpstreamConnection updateWindowSize:forStreamId:] @ 0x1000fc3b8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2UpstreamConnection updateWindowSize:forStreamId:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        int a3,
        int a4)
{
  __int64 v4; // x20
  __int64 v5; // x19
  DLWHTTP2FrameCodec *v7; // x21

  v4 = *(_QWORD *)&a4;
  v5 = *(_QWORD *)&a3;
  if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection codec](self, "codec"));
    -[DLWHTTP2FrameCodec sendWindowUpdateForStreamId:increment:](v7, "sendWindowUpdateForStreamId:increment:", v4, v5);
    objc_release(v7);
  }
}
