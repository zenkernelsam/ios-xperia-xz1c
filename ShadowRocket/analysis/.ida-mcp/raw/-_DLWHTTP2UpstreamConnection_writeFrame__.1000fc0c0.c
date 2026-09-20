// -[DLWHTTP2UpstreamConnection writeFrame:] @ 0x1000fc0c0
void __cdecl -[DLWHTTP2UpstreamConnection writeFrame:](DLWHTTP2UpstreamConnection *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTP2FrameCodec *v5; // x21
  void *v6; // x20
  unsigned int v7; // w21
  DLWHTTP2FrameCodec *v8; // x0
  DLWHTTP2FrameCodec *v9; // x20

  v4 = objc_retain(a3);
  if ( (void *)-[DLWHTTP2UpstreamConnection state](self, "state") == (void *)4 )
  {
    if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)1 )
    {
      if ( (unsigned int)objc_msgSend(v4, "type") == 1 )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection codec](self, "codec"));
        v6 = (void *)-[DLWHTTP2FrameCodec submitRequest:](v5, "submitRequest:", v4);
        objc_release(v5);
        if ( (_DWORD)v6 != -1 )
          objc_msgSend(v4, "setStreamId:", v6);
      }
      else
      {
        v7 = (unsigned int)objc_msgSend(v4, "type");
        v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection codec](self, "codec"));
        v9 = v8;
        if ( v7 )
          -[DLWHTTP2FrameCodec sendFrame:](v8, "sendFrame:", v4);
        else
          -[DLWHTTP2FrameCodec resumeFrame:](v8, "resumeFrame:", v4);
        objc_release(v9);
      }
    }
    else if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)2 )
    {
      -[DLWHTTP2UpstreamConnection writeFrameAsHTTP1Request:](self, "writeFrameAsHTTP1Request:", v4);
    }
  }
  objc_release(v4);
}
