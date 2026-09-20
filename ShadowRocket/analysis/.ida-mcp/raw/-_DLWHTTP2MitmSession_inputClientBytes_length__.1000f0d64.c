// -[DLWHTTP2MitmSession inputClientBytes:length:] @ 0x1000f0d64 size=0x7c
void __cdecl -[DLWHTTP2MitmSession inputClientBytes:length:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  DLWHTTP2FrameCodec *v7; // x22
  unsigned int v8; // w20

  if ( (void *)-[DLWHTTP2MitmSession state](self, "state") != (void *)2 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
    v8 = -[DLWHTTP2FrameCodec receiveBytes:length:](v7, "receiveBytes:length:", a3, a4);
    objc_release(v7);
    if ( v8 )
      -[DLWHTTP2MitmSession notifyProcessData](self, "notifyProcessData");
  }
}