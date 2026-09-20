// -[DLWRuleManager generateLeafCertWithHostname:subjectName:mitm:] @ 0x10016a078
id __cdecl -[DLWRuleManager generateLeafCertWithHostname:subjectName:mitm:](
        DLWRuleManager *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v7; // x23
  id v8; // x20
  id v9; // x21
  DLWLogger *v10; // x22
  NSString *v11; // x22
  NSString *v12; // x24
  NSString *v13; // x26
  DLWLogger *v14; // x24
  NSData *v15; // x25
  void *v16; // x26
  void *v17; // x25
  void *v18; // x24
  __int64 v19; // x26
  void *v20; // x28
  void *v21; // x22
  __int64 v22; // x27
  __int64 v23; // x0
  void *v24; // x28
  int v25; // w19
  id v26; // x0
  DLWLogger *v27; // x19
  NSString *v29; // [xsp+18h] [xbp-128h]
  NSString *v30; // [xsp+30h] [xbp-110h]
  __int64 v31; // [xsp+38h] [xbp-108h] BYREF
  stat v32; // [xsp+40h] [xbp-100h] BYREF
  __int64 v33; // [xsp+D8h] [xbp-68h] BYREF
  __int64 v34; // [xsp+E0h] [xbp-60h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v9 = objc_retain(a5);
  v33 = 0;
  v34 = 0;
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v10,
      "log:format:",
      3,
      CFSTR("cert manager mitm cert parsing subject name %@ => %@"),
      v7,
      v8);
    objc_release(v10);
  }
  v11 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("%lu.cert"),
            (unsigned __int64)objc_msgSend(v9, "CAHash") ^ (unsigned int)objc_msgSend(v8, "fnv1a32") ^ 1));
  v12 = objc_retainAutoreleasedReturnValue(NSTemporaryDirectory());
  v13 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingPathComponent:](v12, "stringByAppendingPathComponent:", v11));
  objc_release(v12);
  memset(&v32, 0, sizeof(v32));
  if ( lstat(-[NSString fileSystemRepresentation](objc_retainAutorelease(v13), "fileSystemRepresentation"), &v32)
    || time(0) - v32.st_mtimespec.tv_sec > 4060799 )
  {
    v30 = v13;
    v16 = objc_msgSend(v9, "CAKey");
    v17 = objc_msgSend(v9, "CACert");
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "passphrase"));
    if ( (unsigned int)sub_100168D00(
                         v16,
                         v17,
                         &v34,
                         &v33,
                         objc_msgSend(objc_retainAutorelease(v8), "UTF8String"),
                         objc_msgSend(objc_retainAutorelease(v7), "UTF8String")) )
    {
      v29 = v11;
      v19 = sub_1002EBC50();
      sub_1002EC778(v19, v17);
      v20 = objc_msgSend(objc_retainAutorelease(v18), "UTF8String");
      v21 = objc_msgSend(objc_retainAutorelease(v7), "UTF8String");
      v22 = v33;
      v23 = sub_1002E4338(
              v20,
              v21,
              v34,
              v33,
              v19,
              objc_msgSend(v9, "keyNID"),
              objc_msgSend(v9, "certNID"),
              objc_msgSend(v9, "iterations"),
              (unsigned int)objc_msgSend(v9, "macIterations"));
      v24 = (void *)v23;
      if ( v23 )
      {
        v31 = 0;
        v25 = sub_1002E4224(v23, &v31);
        sub_1002E41E0(v24);
        v26 = objc_alloc((Class)&OBJC_CLASS___NSData);
        v24 = objc_msgSend(v26, "initWithBytesNoCopy:length:deallocator:", v31, v25, &stru_10071CC40);
      }
      v11 = v29;
      if ( v19 )
      {
        sub_1002EC19C(v19, v17);
        sub_1002EBDD0(v19, sub_10016B69C, sub_10030A26C);
      }
    }
    else
    {
      v24 = 0;
      v22 = v33;
    }
    v13 = v30;
    if ( v22 )
      sub_10030A26C(v22);
    if ( v34 )
      sub_1002CA1D0(v34);
    if ( v24 )
      objc_msgSend(v24, "writeToFile:atomically:", v30, 1);
    if ( byte_100804E10 == 1 )
    {
      v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v27, "log:format:", 3, CFSTR("cert manager mitm cert writing to file => %@"), v7);
      objc_release(v27);
    }
    v15 = objc_retain(v24);
    objc_release(v18);
    objc_release(v15);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("cert manager mitm cert reading from cache file => %@"), v7);
      objc_release(v14);
    }
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithContentsOfFile:options:error:](
              &OBJC_CLASS___NSData,
              "dataWithContentsOfFile:options:error:",
              v13,
              1,
              0));
  }
  objc_release(v13);
  objc_release(v11);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v15);
}
