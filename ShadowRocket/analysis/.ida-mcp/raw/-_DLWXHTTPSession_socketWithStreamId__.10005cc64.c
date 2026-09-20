// -[DLWXHTTPSession socketWithStreamId:] @ 0x10005cc64 size=0x310
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWXHTTPSession socketWithStreamId:](DLWXHTTPSession *self, SEL a2, unsigned int a3)
{
  NSNumber *v4; // x19
  GCDLinkedMap *v5; // x21
  NSNumber *v6; // x19
  void *v7; // x0
  DLWXHTTPConfig *v8; // x21
  unsigned int v9; // w22
  __objc2_class **v10; // x8
  void *v11; // x0
  void *v12; // x8
  __int64 v13; // x22
  GCDLinkedMap *v14; // x21
  NSNumber *v15; // x23
  __int64 v16; // x22
  NSMutableDictionary *v17; // x21
  DLWLogger *v18; // x21
  DLWXHTTPConfig *v19; // x20
  void *v20; // x22
  void *v21; // x23
  void *v22; // x24
  void *v23; // x25
  void *v24; // x0
  id v25; // x20
  void **v27; // [xsp+28h] [xbp-A8h] BYREF
  __int64 v28; // [xsp+30h] [xbp-A0h]
  __int64 (__fastcall *v29)(int, int, id); // [xsp+38h] [xbp-98h]
  void *v30; // [xsp+40h] [xbp-90h]
  DLWXHTTPSession *v31; // [xsp+48h] [xbp-88h]
  id v32; // [xsp+50h] [xbp-80h]
  __int64 *v33; // [xsp+58h] [xbp-78h]
  __int64 v34; // [xsp+60h] [xbp-70h] BYREF
  __int64 *v35; // [xsp+68h] [xbp-68h]
  __int64 v36; // [xsp+70h] [xbp-60h]
  __int64 (__fastcall *v37)(); // [xsp+78h] [xbp-58h]
  __int64 (__fastcall *v38)(); // [xsp+80h] [xbp-50h]
  id v39; // [xsp+88h] [xbp-48h]

  v34 = 0;
  v35 = &v34;
  v36 = 0x3032000000LL;
  v37 = sub_10005CF8C;
  v38 = sub_10005CF9C;
  v39 = 0;
  v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", *(_QWORD *)&a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession lmap](self, "lmap"));
  v27 = _NSConcreteStackBlock;
  v28 = 3254779904LL;
  v29 = sub_10005CFA4;
  v30 = &unk_100719C78;
  v31 = self;
  v6 = objc_retain(v4);
  v32 = v6;
  v33 = &v34;
  -[GCDLinkedMap enumerateKeysAndObjectsUsingBlock:](v5, "enumerateKeysAndObjectsUsingBlock:", &v27);
  objc_release(v5);
  v7 = (void *)v35[5];
  if ( !v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
    v9 = -[DLWXHTTPConfig httpVersion](v8, "httpVersion");
    objc_release(v8);
    v10 = &classRef_DLWXHTTP2Socket;
    if ( v9 != 2 )
      v10 = &classRef_DLWXHTTP3Socket;
    v11 = objc_msgSend(objc_alloc(*v10), "initWithSession:", self);
    v12 = (void *)v35[5];
    v35[5] = (__int64)v11;
    objc_release(v12);
    if ( !(unsigned int)objc_msgSend((id)v35[5], "start") )
    {
      v25 = 0;
      goto LABEL_9;
    }
    ++self->nextSocketId;
    objc_msgSend((id)v35[5], "setSocketId:");
    v13 = v35[5];
    v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession lmap](self, "lmap"));
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithUnsignedShort:](
              &OBJC_CLASS___NSNumber,
              "numberWithUnsignedShort:",
              objc_msgSend((id)v35[5], "socketId")));
    -[GCDLinkedMap setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v13, v15);
    objc_release(v15);
    objc_release(v14);
    v16 = v35[5];
    v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession map](self, "map"));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v17, "setObject:forKeyedSubscript:", v16, v6);
    objc_release(v17);
    if ( byte_100804E10 == 1 )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
      v20 = (void *)-[DLWXHTTPConfig httpVersion](v19, "httpVersion");
      v21 = objc_msgSend((id)v35[5], "socketId");
      v22 = objc_msgSend((id)v35[5], "maxConcurrency");
      v23 = objc_msgSend((id)v35[5], "hMaxReusableSecs");
      v24 = objc_msgSend((id)v35[5], "hMaxRequestTimes");
      -[DLWLogger log:format:](
        v18,
        "log:format:",
        3,
        CFSTR("xhttp http %u socket <%u> max-concurrency <%u> max-reusable-secs <%u> max-request-times <%u>"),
        v20,
        v21,
        v22,
        v23,
        v24,
        v27,
        v28,
        v29,
        v30,
        v31);
      objc_release(v19);
      objc_release(v18);
    }
    v7 = (void *)v35[5];
  }
  v25 = objc_retain(v7);
LABEL_9:
  objc_release(v32);
  objc_release(v6);
  _Block_object_dispose(&v34, 8);
  objc_release(v39);
  return objc_autoreleaseReturnValue(v25);
}