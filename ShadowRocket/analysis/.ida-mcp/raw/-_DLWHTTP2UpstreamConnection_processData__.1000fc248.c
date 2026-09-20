// -[DLWHTTP2UpstreamConnection processData:] @ 0x1000fc248
void __cdecl -[DLWHTTP2UpstreamConnection processData:](DLWHTTP2UpstreamConnection *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTP2FrameCodec *v5; // x20

  v4 = objc_retain(a3);
  if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection codec](self, "codec"));
    -[DLWHTTP2FrameCodec receiveData:](v5, "receiveData:", v4);
    objc_release(v5);
  }
  objc_release(v4);
}
