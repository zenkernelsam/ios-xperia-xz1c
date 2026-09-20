// -[DLWHTTP2ProxyResponse toFrame] @ 0x1000f68e8
id __cdecl -[DLWHTTP2ProxyResponse toFrame](DLWHTTP2ProxyResponse *self, SEL a2)
{
  DLWHTTP2ProxyResponse *v2; // x20
  DLWHTTP2Frame *v3; // x21
  void *v4; // x19
  __int64 v5; // x0
  NSString *v6; // x23
  DLWHTTP2Header *v7; // x22
  NSMutableArray *v8; // x22
  void *v9; // x0
  void *v10; // x24
  __int64 v11; // x20
  void *i; // x21
  void *v13; // x25
  void *v14; // x26
  void *v15; // x28
  unsigned __int8 v16; // w27
  NSDictionary *v17; // x22
  NSData *v18; // x20
  NSUInteger v19; // x22
  DLWHTTP2ProxyResponse *v21; // [xsp+8h] [xbp-158h]
  DLWHTTP2Frame *v22; // [xsp+10h] [xbp-150h]
  _QWORD v23[4]; // [xsp+18h] [xbp-148h] BYREF
  id v24; // [xsp+38h] [xbp-128h]
  __int128 v25; // [xsp+40h] [xbp-120h] BYREF
  __int128 v26; // [xsp+50h] [xbp-110h]
  __int128 v27; // [xsp+60h] [xbp-100h]
  __int128 v28; // [xsp+70h] [xbp-F0h]
  _BYTE v29[128]; // [xsp+80h] [xbp-E0h] BYREF

  v2 = self;
  v3 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTP2Frame frameWithType:streamId:](
           &OBJC_CLASS___DLWHTTP2Frame,
           "frameWithType:streamId:",
           1,
           -[DLWHTTP2ProxyMessage clientStreamId](self, "clientStreamId")));
  -[DLWHTTP2Frame setFlag:](v3, "setFlag:", 4);
  v4 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  if ( -[DLWHTTP2ProxyResponse statusCode](v2, "statusCode") < 1 )
    v5 = 502;
  else
    v5 = -[DLWHTTP2ProxyResponse statusCode](v2, "statusCode");
  v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%d"), v5));
  v7 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTP2Header headerWithName:value:](
           &OBJC_CLASS___DLWHTTP2Header,
           "headerWithName:value:",
           CFSTR(":status"),
           v6));
  objc_msgSend(v4, "addObject:", v7);
  objc_release(v7);
  objc_release(v6);
  if ( -[NSMutableArray count](v2->super._rawHeaders, "count") )
  {
    v21 = v2;
    v22 = v3;
    v27 = 0u;
    v28 = 0u;
    v25 = 0u;
    v26 = 0u;
    v8 = objc_retain(v2->super._rawHeaders);
    v9 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           v8,
           "countByEnumeratingWithState:objects:count:",
           &v25,
           v29,
           16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v26;
      do
      {
        for ( i = 0; i != v10; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v26 != v11 )
            objc_enumerationMutation(v8);
          v13 = *(void **)(*((_QWORD *)&v25 + 1) + 8LL * (_QWORD)i);
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
          if ( (unsigned int)objc_msgSend(v14, "hasPrefix:", CFSTR(":")) )
          {
            objc_release(v14);
          }
          else
          {
            v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
            v16 = +[DLWHTTP2Header isForbiddenHeader:](&OBJC_CLASS___DLWHTTP2Header, "isForbiddenHeader:", v15);
            objc_release(v15);
            objc_release(v14);
            if ( (v16 & 1) == 0 )
              objc_msgSend(v4, "addObject:", v13);
          }
        }
        v10 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                v8,
                "countByEnumeratingWithState:objects:count:",
                &v25,
                v29,
                16);
      }
      while ( v10 );
    }
    objc_release(v8);
    v2 = v21;
    v3 = v22;
  }
  else
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage headers](v2, "headers"));
    v23[0] = _NSConcreteStackBlock;
    v23[1] = 3254779904LL;
    v23[2] = sub_1000F6C10;
    v23[3] = &unk_100718398;
    v24 = objc_retain(v4);
    -[NSDictionary enumerateKeysAndObjectsUsingBlock:](v17, "enumerateKeysAndObjectsUsingBlock:", v23);
    objc_release(v17);
    objc_release(v24);
  }
  -[DLWHTTP2Frame setHeaders:](v3, "setHeaders:", v4);
  if ( -[DLWHTTP2ProxyMessage endStream](v2, "endStream") )
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](v2, "body"));
    v19 = -[NSData length](v18, "length");
    objc_release(v18);
    if ( !v19 )
      -[DLWHTTP2Frame setFlag:](v3, "setFlag:", 1);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v3);
}
