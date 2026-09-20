// -[DLWHTTP2FrameCodec initWithIsServer:delegate:] @ 0x1000ec450
DLWHTTP2FrameCodec *__cdecl -[DLWHTTP2FrameCodec initWithIsServer:delegate:](
        DLWHTTP2FrameCodec *self,
        SEL a2,
        bool a3,
        id a4)
{
  id v6; // x19
  DLWHTTP2FrameCodec *v7; // x0
  DLWHTTP2FrameCodec *v8; // x20
  NSMutableDictionary *v9; // x0
  NSMutableDictionary *pendingHeaders; // x8
  NSMutableDictionary *v11; // x0
  NSMutableDictionary *pendingDataFrames; // x8
  objc_super v14; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a4);
  v14.receiver = self;
  v14.super_class = (Class)&OBJC_CLASS___DLWHTTP2FrameCodec;
  v7 = -[DLWHTTP2FrameCodec init](&v14, "init");
  v8 = v7;
  if ( v7 )
  {
    objc_storeWeak((id *)&v7->_delegate, v6);
    v8->_isServer = a3;
    v9 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    pendingHeaders = v8->_pendingHeaders;
    v8->_pendingHeaders = v9;
    objc_release(pendingHeaders);
    v11 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
    pendingDataFrames = v8->_pendingDataFrames;
    v8->_pendingDataFrames = v11;
    objc_release(pendingDataFrames);
    -[DLWHTTP2FrameCodec setupSession](v8, "setupSession");
  }
  objc_release(v6);
  return v8;
}
