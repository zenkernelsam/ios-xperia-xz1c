// -[DLWHTTP2ProxyRequest toFrame] @ 0x1000f6004
id __cdecl -[DLWHTTP2ProxyRequest toFrame](DLWHTTP2ProxyRequest *self, SEL a2)
{
  void *v3; // x28
  NSString *v4; // x22
  DLWHTTP2Header *v5; // x21
  NSString *v6; // x22
  DLWHTTP2Header *v7; // x21
  NSString *v8; // x22
  DLWHTTP2Header *v9; // x21
  NSString *v10; // x22
  DLWHTTP2Header *v11; // x21
  NSMutableArray *v12; // x21
  void *v13; // x0
  void *v14; // x23
  __int64 v15; // x19
  void *i; // x20
  void *v17; // x24
  void *v18; // x25
  void *v19; // x27
  unsigned __int8 v20; // w26
  NSDictionary *v21; // x21
  __int64 v22; // x3
  DLWHTTP2Frame *v23; // x21
  NSData *v24; // x22
  NSUInteger v25; // x23
  NSData *v26; // x22
  DLWHTTP2ProxyRequest *v28; // [xsp+0h] [xbp-150h]
  void **v29; // [xsp+8h] [xbp-148h] BYREF
  __int64 v30; // [xsp+10h] [xbp-140h]
  __int64 (__fastcall *v31)(int, id); // [xsp+18h] [xbp-138h]
  void *v32; // [xsp+20h] [xbp-130h]
  id v33; // [xsp+28h] [xbp-128h]
  __int128 v34; // [xsp+30h] [xbp-120h] BYREF
  __int128 v35; // [xsp+40h] [xbp-110h]
  __int128 v36; // [xsp+50h] [xbp-100h]
  __int128 v37; // [xsp+60h] [xbp-F0h]
  _BYTE v38[128]; // [xsp+70h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest method](self, "method"));
  v5 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTP2Header headerWithName:value:](
           &OBJC_CLASS___DLWHTTP2Header,
           "headerWithName:value:",
           CFSTR(":method"),
           v4));
  objc_msgSend(v3, "addObject:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest scheme](self, "scheme"));
  v7 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTP2Header headerWithName:value:](
           &OBJC_CLASS___DLWHTTP2Header,
           "headerWithName:value:",
           CFSTR(":scheme"),
           v6));
  objc_msgSend(v3, "addObject:", v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest authority](self, "authority"));
  v9 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTP2Header headerWithName:value:](
           &OBJC_CLASS___DLWHTTP2Header,
           "headerWithName:value:",
           CFSTR(":authority"),
           v8));
  objc_msgSend(v3, "addObject:", v9);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest path](self, "path"));
  v11 = objc_retainAutoreleasedReturnValue(
          +[DLWHTTP2Header headerWithName:value:](
            &OBJC_CLASS___DLWHTTP2Header,
            "headerWithName:value:",
            CFSTR(":path"),
            v10));
  objc_msgSend(v3, "addObject:", v11);
  objc_release(v11);
  objc_release(v10);
  if ( -[NSMutableArray count](self->super._rawHeaders, "count") )
  {
    v36 = 0u;
    v37 = 0u;
    v34 = 0u;
    v35 = 0u;
    v28 = self;
    v12 = objc_retain(self->super._rawHeaders);
    v13 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
            v12,
            "countByEnumeratingWithState:objects:count:",
            &v34,
            v38,
            16);
    if ( v13 )
    {
      v14 = v13;
      v15 = *(_QWORD *)v35;
      do
      {
        for ( i = 0; i != v14; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v35 != v15 )
            objc_enumerationMutation(v12);
          v17 = *(void **)(*((_QWORD *)&v34 + 1) + 8LL * (_QWORD)i);
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "name", v28));
          if ( (unsigned int)objc_msgSend(v18, "hasPrefix:", CFSTR(":")) )
          {
            objc_release(v18);
          }
          else
          {
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "name"));
            v20 = +[DLWHTTP2Header isForbiddenHeader:](&OBJC_CLASS___DLWHTTP2Header, "isForbiddenHeader:", v19);
            objc_release(v19);
            objc_release(v18);
            if ( (v20 & 1) == 0 )
              objc_msgSend(v3, "addObject:", v17);
          }
        }
        v14 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                v12,
                "countByEnumeratingWithState:objects:count:",
                &v34,
                v38,
                16);
      }
      while ( v14 );
    }
    objc_release(v12);
    self = v28;
  }
  else
  {
    v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage headers](self, "headers"));
    v29 = _NSConcreteStackBlock;
    v30 = 3254779904LL;
    v31 = sub_1000F6440;
    v32 = &unk_100718398;
    v33 = objc_retain(v3);
    -[NSDictionary enumerateKeysAndObjectsUsingBlock:](v21, "enumerateKeysAndObjectsUsingBlock:", &v29);
    objc_release(v21);
    objc_release(v33);
  }
  if ( -[DLWHTTP2ProxyMessage remoteStreamId](self, "remoteStreamId", v28, v29, v30, v31, v32) < 1 )
    v22 = 0;
  else
    v22 = -[DLWHTTP2ProxyMessage remoteStreamId](self, "remoteStreamId");
  v23 = objc_retainAutoreleasedReturnValue(+[DLWHTTP2Frame frameWithType:streamId:](&OBJC_CLASS___DLWHTTP2Frame, "frameWithType:streamId:", 1, v22));
  -[DLWHTTP2Frame setHeaders:](v23, "setHeaders:", v3);
  -[DLWHTTP2Frame setFlag:](v23, "setFlag:", 4);
  if ( -[DLWHTTP2ProxyMessage endStream](self, "endStream") )
    -[DLWHTTP2Frame setFlag:](v23, "setFlag:", 1);
  v24 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
  v25 = -[NSData length](v24, "length");
  objc_release(v24);
  if ( v25 )
  {
    v26 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
    -[DLWHTTP2Frame setData:](v23, "setData:", v26);
    objc_release(v26);
    -[DLWHTTP2ProxyMessage setBody:](self, "setBody:", 0);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v23);
}
