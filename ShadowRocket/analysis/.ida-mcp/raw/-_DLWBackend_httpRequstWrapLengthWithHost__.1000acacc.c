// -[DLWBackend httpRequstWrapLengthWithHost:] @ 0x1000acacc size=0x240
unsigned __int64 __cdecl -[DLWBackend httpRequstWrapLengthWithHost:](DLWBackend *self, SEL a2, id a3)
{
  id v4; // x19
  DLWServer *v5; // x22
  NSString *v6; // x23
  DLWServer *v7; // x24
  __CFString *v8; // x20
  void *v9; // x22
  DLWServer *v10; // x22
  id v11; // x23
  void *v12; // x24
  __int64 *v13; // x8
  __int64 v14; // x9
  DLWServer *v15; // x21
  NSString *v16; // x22
  unsigned int v17; // w23
  __int64 v18; // x9
  __int64 v19; // x10
  unsigned __int64 v20; // x21
  _QWORD v22[6]; // [xsp+0h] [xbp-B0h] BYREF
  __int64 v23; // [xsp+30h] [xbp-80h] BYREF
  __int64 *v24; // [xsp+38h] [xbp-78h]
  __int64 v25; // [xsp+40h] [xbp-70h]
  char v26; // [xsp+48h] [xbp-68h]
  __int64 v27; // [xsp+50h] [xbp-60h] BYREF
  __int64 *v28; // [xsp+58h] [xbp-58h]
  __int64 v29; // [xsp+60h] [xbp-50h]
  char *v30; // [xsp+68h] [xbp-48h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v5, "path"));
  if ( -[NSString length](v6, "length") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v7, "path"));
    objc_release(v7);
  }
  else
  {
    v8 = CFSTR("/");
  }
  objc_release(v6);
  objc_release(v5);
  v27 = 0;
  v28 = &v27;
  v29 = 0x2020000000LL;
  v9 = -[__CFString length](v8, "length");
  v30 = (char *)objc_msgSend(v4, "length") + (_QWORD)v9 + 28;
  v23 = 0;
  v24 = &v23;
  v25 = 0x2020000000LL;
  v26 = 0;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParams](v10, "obfsParams"));
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "headers"));
  v22[0] = _NSConcreteStackBlock;
  v22[1] = 3254779904LL;
  v22[2] = sub_1000ACD34;
  v22[3] = &unk_10071A7D0;
  v22[4] = &v27;
  v22[5] = &v23;
  objc_msgSend(v12, "enumerateKeysAndObjectsUsingBlock:", v22);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  v13 = v28;
  v14 = v28[3];
  if ( (v24[3] & 1) == 0 )
  {
    v14 += 27;
    v28[3] = v14;
  }
  v13[3] = v14 + 26;
  v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v16 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v15, "obfs"));
  v17 = -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("httpupgrade"));
  objc_release(v16);
  objc_release(v15);
  v18 = v28[3];
  v19 = 116;
  if ( v17 )
    v19 = 44;
  v20 = v18 + v19;
  v28[3] = v18 + v19;
  _Block_object_dispose(&v23, 8);
  _Block_object_dispose(&v27, 8);
  objc_release(v8);
  objc_release(v4);
  return v20;
}