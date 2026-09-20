// -[DLWHTTP2MitmSession coordinator:didCloseStreamId:] @ 0x1000f4ad4 size=0x164
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2MitmSession coordinator:didCloseStreamId:](DLWHTTP2MitmSession *self, SEL a2, id a3, int a4)
{
  __int64 v4; // x19
  NSMutableDictionary *v6; // x22
  NSNumber *v7; // x23
  void *v8; // x21
  DLWHTTP2Frame *v9; // x22
  DLWHTTP2FrameCodec *v10; // x23
  NSMutableDictionary *v11; // x20
  NSNumber *v12; // x19

  v4 = *(_QWORD *)&a4;
  if ( !-[DLWHTTP2MitmSession isClosed](self, "isClosed", a3) )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v4));
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v7));
    objc_release(v7);
    objc_release(v6);
    if ( !-[DLWHTTP2MitmSession shouldDeferCloseForResponseContext:](self, "shouldDeferCloseForResponseContext:", v8) )
    {
      if ( v8 )
      {
        if ( ((unsigned int)objc_msgSend(v8, "endStreamSentToClient") & 1) == 0 )
        {
          v9 = objc_retainAutoreleasedReturnValue(+[DLWHTTP2Frame frameWithType:streamId:](&OBJC_CLASS___DLWHTTP2Frame, "frameWithType:streamId:", 0, v4));
          -[DLWHTTP2Frame setFlag:](v9, "setFlag:", 1);
          v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
          -[DLWHTTP2FrameCodec sendFrame:](v10, "sendFrame:", v9);
          objc_release(v10);
          objc_release(v9);
        }
      }
      v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
      v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v4));
      -[NSMutableDictionary removeObjectForKey:](v11, "removeObjectForKey:", v12);
      objc_release(v12);
      objc_release(v11);
    }
    objc_release(v8);
  }
}