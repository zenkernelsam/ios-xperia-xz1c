// -[DLWHTTP2MitmSession inputClientData:] @ 0x1000f0ccc size=0x98
void __cdecl -[DLWHTTP2MitmSession inputClientData:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x20
  DLWHTTP2FrameCodec *v5; // x21
  unsigned int v6; // w22

  v4 = objc_retain(a3);
  if ( (void *)-[DLWHTTP2MitmSession state](self, "state") != (void *)2 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
    v6 = -[DLWHTTP2FrameCodec receiveBytes:length:](
           v5,
           "receiveBytes:length:",
           objc_msgSend(objc_retainAutorelease(v4), "bytes"),
           objc_msgSend(v4, "length"));
    objc_release(v5);
    if ( v6 )
      -[DLWHTTP2MitmSession notifyProcessData](self, "notifyProcessData");
  }
  objc_release(v4);
}