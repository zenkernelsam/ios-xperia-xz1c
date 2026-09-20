// -[DLWServerManager _synchronizeFileSilent:] @ 0x100071050
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWServerManager _synchronizeFileSilent:](DLWServerManager *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x20
  DLWSentinel *v5; // x21
  unsigned int v6; // w21
  const char *v7; // x2
  const void *v8; // x20
  char *v9; // x22
  _BYTE *v10; // x23
  NSData *v11; // x0
  NSData *v12; // x20
  NSString *v13; // x22
  NSMutableArray *v14; // x21
  NSString *v15; // x23
  NSFileManager *v16; // x21
  NSDate *v17; // x22
  NSDictionary *v18; // x23
  NSString *v19; // x24
  id v20; // x19
  id v21; // [xsp+0h] [xbp-50h] BYREF
  NSFileAttributeKey v22; // [xsp+8h] [xbp-48h] BYREF
  NSDate *v23; // [xsp+10h] [xbp-40h] BYREF

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager sentinel](self, "sentinel"));
  -[DLWSentinel increase](v5, "increase");
  objc_release(v5);
  v6 = -[DLWServerManager _needsSynchronize](self, "_needsSynchronize");
  if ( !v6 && !-[DLWServerManager serverIdChanged](self, "serverIdChanged") )
    return;
  -[DLWServerManager setSilentOnce:](self, "setSilentOnce:", v3);
  -[DLWServerManager setIsSelfModified:](self, "setIsSelfModified:", 1);
  if ( v6 == 1 )
  {
    v7 = "\x01";
LABEL_8:
    v11 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v7, 1));
    goto LABEL_9;
  }
  if ( !-[DLWServerManager serverIdChanged](self, "serverIdChanged") )
  {
    v7 = (const char *)&unk_10055F100;
    goto LABEL_8;
  }
  -[DLWServerManager setServerIdChanged:](self, "setServerIdChanged:", 0);
  v8 = objc_msgSend((id)qword_100801478, "UTF8String");
  v9 = (char *)objc_msgSend((id)qword_100801478, "length");
  v10 = malloc((size_t)(v9 + 1));
  *v10 = 2;
  memcpy(v10 + 1, v8, (size_t)v9);
  v11 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v10,
            v9 + 1,
            1));
LABEL_9:
  v12 = v11;
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServerManager metaPath](self, "metaPath", CFAbsoluteTimeGetCurrent()));
  -[NSData writeToFile:atomically:](v12, "writeToFile:atomically:", v13, 1);
  objc_release(v13);
  if ( v6 )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWServerManager resourcePath](self, "resourcePath"));
    +[NSKeyedArchiver safe_archiveRootObject:toFile:](
      &OBJC_CLASS___NSKeyedArchiver,
      "safe_archiveRootObject:toFile:",
      v14,
      v15);
    objc_release(v15);
    objc_release(v14);
    -[DLWServerManager setWidgetServersChanged:](self, "setWidgetServersChanged:", 1);
  }
  v16 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v22 = NSFileModificationDate;
  v17 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
  v23 = v17;
  v18 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            &v23,
            &v22,
            1));
  v19 = objc_retainAutoreleasedReturnValue(-[DLWServerManager statePath](self, "statePath"));
  v21 = 0;
  -[NSFileManager setAttributes:ofItemAtPath:error:](v16, "setAttributes:ofItemAtPath:error:", v18, v19, &v21);
  v20 = objc_retain(v21);
  objc_release(v19);
  objc_release(v18);
  objc_release(v17);
  objc_release(v16);
  CFAbsoluteTimeGetCurrent();
  objc_release(v20);
  objc_release(v12);
}
