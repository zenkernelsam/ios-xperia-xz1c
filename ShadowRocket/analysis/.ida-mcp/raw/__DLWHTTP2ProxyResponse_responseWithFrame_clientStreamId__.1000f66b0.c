// +[DLWHTTP2ProxyResponse responseWithFrame:clientStreamId:] @ 0x1000f66b0
// local variable allocation has failed, the output may be wrong!
DLWHTTP2ProxyResponse *__cdecl +[DLWHTTP2ProxyResponse responseWithFrame:clientStreamId:](id a1, SEL a2, id a3, int a4)
{
  __int64 v4; // x21
  id v5; // x20
  DLWHTTP2ProxyResponse *v6; // x19
  void *v7; // x22
  void *v8; // x0
  void *v9; // x24
  __int64 v10; // x20
  void *i; // x21
  void *v12; // x26
  void *v13; // x27
  unsigned int v14; // w28
  void *v15; // x26
  void *v16; // x27
  int v17; // w28
  id v19; // [xsp+0h] [xbp-130h]
  void *v20; // [xsp+8h] [xbp-128h]
  __int128 v21; // [xsp+10h] [xbp-120h] BYREF
  __int128 v22; // [xsp+20h] [xbp-110h]
  __int128 v23; // [xsp+30h] [xbp-100h]
  __int128 v24; // [xsp+40h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+50h] [xbp-E0h] BYREF

  v4 = *(_QWORD *)&a4;
  v5 = objc_retain(a3);
  v6 = objc_alloc_init(&OBJC_CLASS___DLWHTTP2ProxyResponse);
  -[DLWHTTP2ProxyMessage setRemoteStreamId:](v6, "setRemoteStreamId:", objc_msgSend(v5, "streamId"));
  -[DLWHTTP2ProxyMessage setClientStreamId:](v6, "setClientStreamId:", v4);
  -[DLWHTTP2ProxyMessage setEndStream:](v6, "setEndStream:", objc_msgSend(v5, "hasFlag:", 1));
  v19 = v5;
  v20 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v21 = 0u;
  v22 = 0u;
  v23 = 0u;
  v24 = 0u;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "headers"));
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v22;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v22 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(void **)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "name"));
        v14 = (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR(":status"));
        objc_release(v13);
        if ( v14 )
        {
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "value"));
          -[DLWHTTP2ProxyResponse setStatusCode:](v6, "setStatusCode:", objc_msgSend(v15, "intValue"));
          objc_release(v15);
        }
        else
        {
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "name"));
          v17 = (unsigned __int8)objc_msgSend(v16, "hasPrefix:", CFSTR(":"));
          objc_release(v16);
          if ( (v17 & 1) == 0 )
            objc_msgSend(v20, "addObject:", v12);
        }
      }
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
  -[DLWHTTP2ProxyMessage setRawHeaders:](v6, "setRawHeaders:", v20);
  objc_release(v20);
  objc_release(v19);
  return objc_autoreleaseReturnValue(v6);
}
