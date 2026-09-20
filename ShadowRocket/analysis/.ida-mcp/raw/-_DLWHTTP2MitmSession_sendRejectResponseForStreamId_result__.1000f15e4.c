// -[DLWHTTP2MitmSession sendRejectResponseForStreamId:result:] @ 0x1000f15e4 size=0x1b4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2MitmSession sendRejectResponseForStreamId:result:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        int a3,
        id a4)
{
  __int64 v4; // x20
  id v6; // x19
  DLWHTTP2FrameCodec *v7; // x21
  void *v8; // x0
  unsigned __int64 v9; // x0
  int v10; // w9
  int v11; // w8
  const __CFString *v12; // x2
  _QWORD *v13; // x0
  NSData *v14; // x22
  const __CFString *v15; // x4
  _QWORD *v16; // x0
  const __CFString *v17; // x4
  DLWHTTP2MitmSession *v18; // x0
  __int64 v19; // x2
  __int64 v20; // x3

  v4 = *(_QWORD *)&a3;
  v6 = objc_retain(a4);
  if ( (unsigned int)objc_msgSend(v6, "isRejectDrop") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
    -[DLWHTTP2FrameCodec sendRstStreamForStreamId:errorCode:](v7, "sendRstStreamForStreamId:errorCode:", v4, 8);
    v8 = v7;
LABEL_22:
    objc_release(v8);
    goto LABEL_23;
  }
  v9 = (unsigned __int64)objc_msgSend(v6, "value");
  if ( (v9 & 0x10) != 0 )
    v10 = 63;
  else
    v10 = 15;
  v11 = v10 & (v9 >> 8);
  if ( v11 <= 4 )
  {
    if ( (unsigned int)(v11 - 3) >= 2 )
    {
      if ( v11 == 1 )
      {
        v12 = CFSTR("{}");
        goto LABEL_20;
      }
      if ( v11 == 2 )
      {
        v12 = CFSTR("[]");
LABEL_20:
        v14 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v12, 2));
        v15 = CFSTR("application/json");
        goto LABEL_21;
      }
      goto LABEL_17;
    }
    v16 = (_QWORD *)sub_1000A52A8();
    v14 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v16[1], *v16));
    v15 = CFSTR("image/gif");
    goto LABEL_21;
  }
  if ( v11 != 5 && v11 != 7 )
  {
    if ( v11 != 8 )
    {
LABEL_17:
      v18 = self;
      v19 = v4;
      v20 = 404;
      v17 = 0;
      goto LABEL_18;
    }
    v13 = (_QWORD *)sub_1000A52B4();
    v14 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v13[1], *v13));
    v15 = CFSTR("video/mp4");
LABEL_21:
    -[DLWHTTP2MitmSession sendRejectResponseForStreamId:statusCode:contentType:body:](
      self,
      "sendRejectResponseForStreamId:statusCode:contentType:body:",
      v4,
      200,
      v15,
      v14);
    v8 = v14;
    goto LABEL_22;
  }
  v17 = CFSTR("text/plain");
  v18 = self;
  v19 = v4;
  v20 = 200;
LABEL_18:
  -[DLWHTTP2MitmSession sendRejectResponseForStreamId:statusCode:contentType:body:](
    v18,
    "sendRejectResponseForStreamId:statusCode:contentType:body:",
    v19,
    v20,
    v17,
    0);
LABEL_23:
  objc_release(v6);
}