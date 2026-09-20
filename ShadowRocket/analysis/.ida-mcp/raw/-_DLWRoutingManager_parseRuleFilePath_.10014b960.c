// -[DLWRoutingManager parseRuleFilePath] @ 0x10014b960
id __cdecl -[DLWRoutingManager parseRuleFilePath](DLWRoutingManager *self, SEL a2)
{
  DLWSceneItem *v3; // x20
  __int64 v4; // x0
  __int64 v5; // x1
  DLWSceneItem *v6; // x20
  NSString *v7; // x19
  id v8; // x20
  void *v9; // x21
  NSString *v10; // x23
  void *v11; // x22
  NSFileManager *v12; // x21
  NSString *v13; // x23
  NSString *v14; // x22
  id v15; // x23
  void *v16; // x21
  void *v17; // x24
  void *v18; // x25
  NSString *v19; // x23
  NSFileManager *v20; // x22
  void *v21; // x24
  NSString *v22; // x22
  NSFileManager *v23; // x23
  NSString *v24; // x0
  NSBundle *v25; // x24
  NSBundle *v27; // x22
  id v28; // x23

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
  objc_release(v3);
  if ( v3 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem rule](v6, "rule"));
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  v8 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v4, v5));
  if ( !v7 || !-[NSString length](v7, "length") )
  {
    v11 = 0;
LABEL_9:
    v15 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "configRuleFileName"));
    objc_release(v15);
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "path"));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "stringByAppendingString:", CFSTR(".rule")));
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "stringByAppendingPathComponent:", v18));
    objc_release(v11);
    objc_release(v18);
    objc_release(v17);
    v20 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    LODWORD(v17) = -[NSFileManager fileExistsAtPath:](v20, "fileExistsAtPath:", v19);
    objc_release(v20);
    if ( !(_DWORD)v17 )
    {
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "path"));
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "stringByAppendingPathComponent:", CFSTR("default.db.rule")));
      objc_release(v19);
      objc_release(v21);
      v23 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
      LODWORD(v21) = -[NSFileManager fileExistsAtPath:](v23, "fileExistsAtPath:", v22);
      objc_release(v23);
      if ( (_DWORD)v21 )
      {
        v24 = v22;
LABEL_14:
        v13 = objc_retain(v24);
        v14 = v13;
LABEL_15:
        objc_release(v16);
        goto LABEL_16;
      }
      v25 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
      v19 = objc_retainAutoreleasedReturnValue(-[NSBundle pathForResource:ofType:](v25, "pathForResource:ofType:", CFSTR("default"), CFSTR("rule")));
      objc_release(v22);
      objc_release(v25);
      if ( !v19 )
      {
        v27 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
        v28 = objc_retainAutoreleasedReturnValue(-[NSBundle packetTunnelPath](v27, "packetTunnelPath"));
        objc_release(v27);
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "stringByAppendingPathComponent:", CFSTR("default.rule")));
        objc_release(v28);
        v13 = 0;
        goto LABEL_15;
      }
    }
    v24 = v19;
    goto LABEL_14;
  }
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "path"));
  v10 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@.rule"), v7));
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "stringByAppendingPathComponent:", v10));
  objc_release(v10);
  objc_release(v9);
  v12 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  LODWORD(v10) = -[NSFileManager fileExistsAtPath:](v12, "fileExistsAtPath:", v11);
  objc_release(v12);
  if ( !(_DWORD)v10 )
    goto LABEL_9;
  v13 = objc_retain(v11);
  v14 = v13;
LABEL_16:
  objc_release(v8);
  objc_release(v13);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v14);
}
