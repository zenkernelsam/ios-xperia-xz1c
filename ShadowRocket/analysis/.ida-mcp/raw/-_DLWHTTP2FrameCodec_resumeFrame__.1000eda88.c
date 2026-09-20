// -[DLWHTTP2FrameCodec resumeFrame:] @ 0x1000eda88
void __cdecl -[DLWHTTP2FrameCodec resumeFrame:](DLWHTTP2FrameCodec *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *pendingDataFrames; // x21
  NSNumber *v6; // x22
  void *v7; // x21
  void *v8; // x22

  v4 = objc_retain(a3);
  pendingDataFrames = self->_pendingDataFrames;
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "streamId")));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](pendingDataFrames, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "data"));
    objc_msgSend(v7, "appendData:", v8);
    objc_release(v8);
    if ( (unsigned int)objc_msgSend(v4, "hasFlag:", 1) )
      objc_msgSend(v7, "setDeferred:", 0);
    nghttp2_session_resume_data((__int64)self->_session, (__int64)objc_msgSend(v4, "streamId"));
    -[DLWHTTP2FrameCodec sendSession](self, "sendSession");
  }
  else
  {
    -[DLWHTTP2FrameCodec sendFrame:](self, "sendFrame:", v4);
  }
  objc_release(v7);
  objc_release(v4);
}
