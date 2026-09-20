// -[DLWHTTP2FrameCodec receiveData:] @ 0x1000ed75c
bool __cdecl -[DLWHTTP2FrameCodec receiveData:](DLWHTTP2FrameCodec *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x19
  void *v7; // x21
  void *v8; // x22

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "bytes");
  v8 = objc_msgSend(v6, "length");
  objc_release(v6);
  return -[DLWHTTP2FrameCodec receiveBytes:length:](self, "receiveBytes:length:", v7, v8);
}
