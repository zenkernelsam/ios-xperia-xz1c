// -[DLWHTTP2MitmSession sendRedirectResponseForStreamId:location:method:] @ 0x1000f1a24 size=0x1fc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2MitmSession sendRedirectResponseForStreamId:location:method:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        int a3,
        id a4,
        id a5)
{
  __int64 v6; // x21
  id v8; // x19
  id v9; // x23
  __int64 v10; // x25
  void *v11; // x22
  NSString *v12; // x25
  DLWHTTP2Header *v13; // x24
  DLWHTTP2Header *v14; // x24
  DLWHTTP2Header *v15; // x23
  DLWHTTP2Frame *v16; // x21
  DLWHTTP2FrameCodec *v17; // x20

  v6 = *(_QWORD *)&a3;
  v8 = objc_retain(a5);
  v9 = objc_retain(a4);
  v10 = 302;
  if ( ((unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("GET")) & 1) == 0 )
  {
    if ( (unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("HEAD")) )
      v10 = 302;
    else
      v10 = 307;
  }
  v11 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v12 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%d"), v10));
  v13 = objc_retainAutoreleasedReturnValue(
          +[DLWHTTP2Header headerWithName:value:](
            &OBJC_CLASS___DLWHTTP2Header,
            "headerWithName:value:",
            CFSTR(":status"),
            v12));
  objc_msgSend(v11, "addObject:", v13);
  objc_release(v13);
  objc_release(v12);
  v14 = objc_retainAutoreleasedReturnValue(
          +[DLWHTTP2Header headerWithName:value:](
            &OBJC_CLASS___DLWHTTP2Header,
            "headerWithName:value:",
            CFSTR("location"),
            v9));
  objc_release(v9);
  objc_msgSend(v11, "addObject:", v14);
  objc_release(v14);
  v15 = objc_retainAutoreleasedReturnValue(
          +[DLWHTTP2Header headerWithName:value:](
            &OBJC_CLASS___DLWHTTP2Header,
            "headerWithName:value:",
            CFSTR("content-length"),
            CFSTR("0")));
  objc_msgSend(v11, "addObject:", v15);
  objc_release(v15);
  v16 = objc_retainAutoreleasedReturnValue(+[DLWHTTP2Frame frameWithType:streamId:](&OBJC_CLASS___DLWHTTP2Frame, "frameWithType:streamId:", 1, v6));
  -[DLWHTTP2Frame setFlag:](v16, "setFlag:", 4);
  -[DLWHTTP2Frame setFlag:](v16, "setFlag:", 1);
  -[DLWHTTP2Frame setHeaders:](v16, "setHeaders:", v11);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession codec](self, "codec"));
  -[DLWHTTP2FrameCodec sendFrame:](v17, "sendFrame:", v16);
  objc_release(v17);
  objc_release(v16);
  objc_release(v11);
  objc_release(v8);
}