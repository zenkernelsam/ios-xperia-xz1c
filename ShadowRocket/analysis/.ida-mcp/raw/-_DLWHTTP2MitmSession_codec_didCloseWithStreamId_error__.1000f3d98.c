// -[DLWHTTP2MitmSession codec:didCloseWithStreamId:error:] @ 0x1000f3d98 size=0x154
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2MitmSession codec:didCloseWithStreamId:error:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        id a3,
        int a4,
        id a5)
{
  __int64 v5; // x21
  NSMutableDictionary *v7; // x22
  NSNumber *v8; // x23
  void *v9; // x20
  void *v10; // x22
  void *v11; // x22
  DLWHTTP2ProxyCoordinator *v12; // x22
  NSMutableDictionary *v13; // x22
  NSNumber *v14; // x21

  v5 = *(_QWORD *)&a4;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts", a3, *(_QWORD *)&a4, a5));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v8));
  objc_release(v8);
  objc_release(v7);
  if ( v9 && ((unsigned int)objc_msgSend(v9, "endStreamSentToClient") & 1) == 0 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "pendingMessage"));
    objc_release(v10);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "pendingMessage"));
      objc_msgSend(v11, "cancelWithoutCallback");
      objc_release(v11);
      objc_msgSend(v9, "setPendingMessage:", 0);
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession coordinator](self, "coordinator"));
    -[DLWHTTP2ProxyCoordinator closeStream:](v12, "closeStream:", v5);
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession streamContexts](self, "streamContexts"));
    v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
    -[NSMutableDictionary removeObjectForKey:](v13, "removeObjectForKey:", v14);
    objc_release(v14);
    objc_release(v13);
  }
  -[DLWHTTP2MitmSession notifyProcessData](self, "notifyProcessData");
  objc_release(v9);
}