// -[DLWHTTP2MitmSession sendRejectResponseForStreamId:statusCode:contentType:body:] @ 0x1000f1798 size=0x28c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2MitmSession sendRejectResponseForStreamId:statusCode:contentType:body:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        int a3,
        int a4,
        id a5,
        id a6)
{
  __int64 v7; // x24
  __int64 v8; // x23
  id v10; // x19
  id v11; // x20
  void *v12; // x21
  NSString *v13; // x24
  DLWHTTP2Header *v14; // x25
  DLWHTTP2Header *v15; // x24
  NSString *v16; // x25
  DLWHTTP2Header *v17; // x24
  DLWHTTP2Frame *v18; // x24
  DLWHTTP2FrameCodec *v19; // x25
  DLWHTTP2Frame *v20; // x23
  DLWHTTP2FrameCodec *v21; // x22

  v7 = *(_QWORD *)&a4;
  v8 = *(_QWORD *)&a3;
  v10 = objc_retain(a5);
  v11 = objc_retain(a6);
  v12 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v13 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%d"), v7));
  v14 = objc_retainAutoreleasedReturnValue(
          +[DLWHTTP2Header headerWithName:value:](
            &OBJC_CLASS___DLWHTTP2Header,
            "headerWithName:value:",
            CFSTR(":status"),
            v13));
  objc_msgSend(v12, "addObject:", v14);
  objc_release(v14);
  objc_release(v13);
  if ( v10 )
  {
    v15 = objc_retainAutoreleasedReturnValue(
            +[DLWHTTP2Header headerWithName:value:](
              &OBJC_CLASS___DLWHTTP2Header,
              "headerWithName:value:",
              CFSTR("content-type"),
              v10));
    objc_msgSend(v12, "addObject:", v15);
    objc_release(v15);
  }
  if ( objc_msgSend(v11, "length") )
  {
    v16 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("%lu"),
              objc_msgSend(v11, "length")));
    v17 = objc_retainAutoreleasedReturnValue(
            +[DLWHTTP2Header headerWithName:value:](
              &OBJC_CLASS___DLWHTTP2Header,
              "headerWithName:value:",
              CFSTR("content-length"),
              v16));
    objc_msgSend(v12, "addObject:", v17);
    objc_release(v17);
    objc_release(v16);
  }
  v18 = objc_retainAutoreleasedReturnValue(+[DLWHTTP2Frame frameWithType:streamId:](&OBJC_CLASS___DLWHTTP2Frame, "frameWithType:streamId:", 1, v8));
  -[DLWHTTP2Frame setFlag:](v18, "setFlag:", 4);
  if ( !objc_msgSend(v11, "length") )
    -[DLWHTTP2Frame setFlag:](v18, "setFlag:", 1);
  -[DLWHTTP2Frame setHeaders:](v18, "setHeaders:", v12);
  v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
  -[DLWHTTP2FrameCodec sendFrame:](v19, "sendFrame:", v18);
  objc_release(v19);
  if ( objc_msgSend(v11, "length") )
  {
    v20 = objc_retainAutoreleasedReturnValue(+[DLWHTTP2Frame frameWithType:streamId:](&OBJC_CLASS___DLWHTTP2Frame, "frameWithType:streamId:", 0, v8));
    -[DLWHTTP2Frame setData:](v20, "setData:", v11);
    -[DLWHTTP2Frame setFlag:](v20, "setFlag:", 1);
    v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
    -[DLWHTTP2FrameCodec sendFrame:](v21, "sendFrame:", v20);
    objc_release(v21);
    objc_release(v20);
  }
  objc_release(v18);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
}