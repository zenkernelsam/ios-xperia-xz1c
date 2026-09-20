// -[DLWWidgetManager selectServer:] @ 0x10006a368
void __cdecl -[DLWWidgetManager selectServer:](DLWWidgetManager *self, SEL a2, id a3)
{
  id v3; // x19
  id v4; // x0
  void *v5; // x8
  id v6; // x20
  void *v7; // x21
  id v8; // x20
  void *v9; // x21
  id v10; // x19
  const void *v11; // x19
  char *v12; // x20
  _BYTE *v13; // x21
  NSData *v14; // x19
  __int64 v15; // x1
  id v16; // x20
  void *v17; // x22
  void *v18; // x21
  void *v19; // x22
  NSFileManager *v20; // x22
  NSDate *v21; // x23
  NSDictionary *v22; // x24
  NSFileAttributeKey v23; // [xsp+8h] [xbp-48h] BYREF
  NSDate *v24; // [xsp+10h] [xbp-40h] BYREF

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "uuid"));
  v5 = (void *)qword_100801478;
  qword_100801478 = (__int64)v4;
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "uuid"));
  objc_msgSend(v6, "setProxyServerId:", v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "localizedDescription"));
  objc_release(v3);
  objc_msgSend(v8, "setProxyServerName:", v9);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  objc_msgSend(v10, "synchronize");
  objc_release(v10);
  v11 = objc_msgSend((id)qword_100801478, "UTF8String");
  v12 = (char *)objc_msgSend((id)qword_100801478, "length");
  v13 = malloc((size_t)(v12 + 1));
  *v13 = 2;
  memcpy(v13 + 1, v11, (size_t)v12);
  v14 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v13,
            v12 + 1,
            1));
  v16 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v14, v15));
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "path"));
  v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "stringByAppendingPathComponent:", CFSTR("ServerManager")));
  objc_release(v17);
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "stringByAppendingString:", CFSTR(".meta")));
  -[NSData writeToFile:atomically:](v14, "writeToFile:atomically:", v19, 0);
  objc_release(v19);
  v20 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v23 = NSFileModificationDate;
  v21 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
  v24 = v21;
  v22 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            &v24,
            &v23,
            1));
  -[NSFileManager setAttributes:ofItemAtPath:error:](v20, "setAttributes:ofItemAtPath:error:", v22, v18, 0);
  objc_release(v22);
  objc_release(v21);
  objc_release(v20);
  objc_release(v18);
  objc_release(v16);
  objc_release(v14);
}
