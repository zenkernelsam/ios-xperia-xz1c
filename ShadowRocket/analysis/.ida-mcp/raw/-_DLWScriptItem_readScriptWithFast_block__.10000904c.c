// -[DLWScriptItem readScriptWithFast:block:] @ 0x10000904c
void __cdecl -[DLWScriptItem readScriptWithFast:block:](DLWScriptItem *self, SEL a2, bool a3, id a4)
{
  void (__fastcall **v5)(id, NSError *); // x19
  NSURL *v6; // x20
  id v7; // x20
  unsigned int v8; // w23
  NSURL *v9; // x22
  NSURL *v10; // x24
  bool v11; // w26
  void *v12; // x0
  __int64 v13; // x1
  NSFileManager *v14; // x22
  NSURL *v15; // x24
  DLWLogger *v16; // x25
  id v17; // x22
  NSFileManager *v18; // x25
  NSString *v19; // x26
  unsigned __int8 v20; // w27
  DLWLogger *v21; // x25
  NSFileManager *v22; // x26
  DLWLogger *v23; // x26
  NSURL *v24; // x27
  NSString *v25; // x24
  int v26; // w25
  DLWLogger *v27; // x21
  NSDictionary *v28; // x23
  NSError *v29; // x21
  double v30; // d8
  unsigned __int64 v31; // x0
  double v32; // d0
  stat v33; // [xsp+10h] [xbp-110h] BYREF
  NSErrorUserInfoKey v34; // [xsp+A0h] [xbp-80h] BYREF
  const __CFString *v35; // [xsp+A8h] [xbp-78h] BYREF

  v5 = (void (__fastcall **)(id, NSError *))objc_retain(a4);
  if ( !self->_code )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem fileURL](self, "fileURL"));
    objc_release(v6);
    if ( !v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem scriptPath](self, "scriptPath"));
      v8 = -[DLWScriptItem isRemoteScript](self, "isRemoteScript");
      if ( v8 )
      {
        v9 = (NSURL *)objc_retainAutoreleasedReturnValue(-[DLWScriptItem cacheURL](self, "cacheURL"));
        v10 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v7));
        objc_release(v10);
        v11 = v10 == 0;
        goto LABEL_22;
      }
      v12 = objc_msgSend(v7, "hasPrefix:", CFSTR("Script/"));
      if ( (_DWORD)v12 )
      {
        v14 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
        v15 = objc_retainAutoreleasedReturnValue(-[NSFileManager URLForUbiquityContainerIdentifier:](v14, "URLForUbiquityContainerIdentifier:", 0));
        objc_release(v14);
        if ( v15 )
        {
          v16 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Documents/%@"), v7));
          v9 = objc_retainAutoreleasedReturnValue(-[NSURL URLByAppendingPathComponent:](v15, "URLByAppendingPathComponent:", v16));
        }
        else
        {
          if ( byte_100804E10 != 1 )
          {
            v9 = 0;
            goto LABEL_21;
          }
          v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("script try to read js file in cloud driver error"));
          v9 = 0;
        }
        goto LABEL_20;
      }
      v17 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v12, v13));
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "URLByAppendingPathComponent:", CFSTR("Script")));
      objc_release(v17);
      v9 = objc_retainAutoreleasedReturnValue(+[NSURL fileURLWithPath:relativeToURL:](&OBJC_CLASS___NSURL, "fileURLWithPath:relativeToURL:", v7, v15));
      v18 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
      v19 = objc_retainAutoreleasedReturnValue(-[NSURL path](v9, "path"));
      v20 = -[NSFileManager fileExistsAtPath:](v18, "fileExistsAtPath:", v19);
      objc_release(v19);
      objc_release(v18);
      if ( (v20 & 1) != 0 )
      {
LABEL_21:
        objc_release(v15);
        v11 = 1;
LABEL_22:
        memset(&v33, 0, sizeof(v33));
        v25 = objc_retainAutoreleasedReturnValue(-[NSURL path](v9, "path"));
        v26 = stat(-[NSString fileSystemRepresentation](objc_retainAutorelease(v25), "fileSystemRepresentation"), &v33);
        objc_release(v25);
        if ( v26 )
        {
          if ( v11 )
          {
            if ( byte_100804E10 == 1 )
            {
              v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](v27, "log:format:", 3, CFSTR("script js file is not found => %@"), v7);
              objc_release(v27);
            }
            v34 = NSLocalizedDescriptionKey;
            v35 = CFSTR("File not found");
            v28 = objc_retainAutoreleasedReturnValue(
                    +[NSDictionary dictionaryWithObjects:forKeys:count:](
                      &OBJC_CLASS___NSDictionary,
                      "dictionaryWithObjects:forKeys:count:",
                      &v35,
                      &v34,
                      1));
            v29 = objc_retainAutoreleasedReturnValue(
                    +[NSError errorWithDomain:code:userInfo:](
                      &OBJC_CLASS___NSError,
                      "errorWithDomain:code:userInfo:",
                      CFSTR("DLWSccriptError"),
                      -5,
                      v28));
            objc_release(v28);
            v5[2](v5, v29);
            objc_release(v29);
            goto LABEL_37;
          }
          -[DLWScriptItem updateScriptWithIgnored:block:](self, "updateScriptWithIgnored:block:", 0, v5);
          if ( v8 && -[DLWScriptItem scriptUpdateInterval](self, "scriptUpdateInterval") )
          {
            v32 = (double)-[DLWScriptItem scriptUpdateInterval](self, "scriptUpdateInterval");
LABEL_35:
            -[DLWScriptItem startUpdateWithDelay:](self, "startUpdateWithDelay:", v32);
          }
        }
        else
        {
          -[DLWScriptItem setFileURL:](self, "setFileURL:", v9);
          v5[2](v5, 0);
          if ( v8 )
          {
            if ( !-[DLWScriptItem scriptUpdateInterval](self, "scriptUpdateInterval") )
            {
              -[DLWScriptItem updateScriptWithIgnored:block:](
                self,
                "updateScriptWithIgnored:block:",
                1,
                &stru_1007185B8);
              goto LABEL_37;
            }
            v30 = (double)(time(0) - v33.st_mtimespec.tv_sec);
            v31 = -[DLWScriptItem scriptUpdateInterval](self, "scriptUpdateInterval");
            v32 = 0.0;
            if ( v30 <= (double)v31 )
              v32 = v30;
            goto LABEL_35;
          }
        }
LABEL_37:
        objc_release(v7);
        objc_release(v9);
        goto LABEL_4;
      }
      if ( byte_100804E10 == 1 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v21, "log:format:", 3, CFSTR("script try to read js file in cloud driver => %@"), v7);
        objc_release(v21);
      }
      v22 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
      v16 = objc_retainAutoreleasedReturnValue(-[NSFileManager URLForUbiquityContainerIdentifier:](v22, "URLForUbiquityContainerIdentifier:", 0));
      objc_release(v22);
      if ( v16 )
      {
        v23 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Documents/%@"), v7));
        v24 = objc_retainAutoreleasedReturnValue(-[DLWLogger URLByAppendingPathComponent:](v16, "URLByAppendingPathComponent:", v23));
        objc_release(v9);
        v9 = v24;
      }
      else
      {
        if ( byte_100804E10 != 1 )
        {
LABEL_20:
          objc_release(v16);
          goto LABEL_21;
        }
        v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("script try to read js file in cloud driver error"));
      }
      objc_release(v23);
      goto LABEL_20;
    }
  }
  v5[2](v5, 0);
LABEL_4:
  objc_release(v5);
}
