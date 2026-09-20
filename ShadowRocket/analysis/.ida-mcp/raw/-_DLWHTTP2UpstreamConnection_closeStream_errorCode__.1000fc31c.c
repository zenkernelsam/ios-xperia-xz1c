// -[DLWHTTP2UpstreamConnection closeStream:errorCode:] @ 0x1000fc31c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2UpstreamConnection closeStream:errorCode:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        int a3,
        unsigned int a4)
{
  __int64 v4; // x21
  __int64 v5; // x19
  DLWHTTP2FrameCodec *v7; // x20
  DLWHTTP2H1Simulator *v8; // x20

  v4 = *(_QWORD *)&a4;
  v5 = *(_QWORD *)&a3;
  if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection codec](self, "codec"));
    -[DLWHTTP2FrameCodec sendRstStreamForStreamId:errorCode:](v7, "sendRstStreamForStreamId:errorCode:", v5, v4);
    objc_release(v7);
  }
  else if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)2 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection h1Simulator](self, "h1Simulator"));
    -[DLWHTTP2H1Simulator closeStream:](v8, "closeStream:", v5);
    objc_release(v8);
  }
}
