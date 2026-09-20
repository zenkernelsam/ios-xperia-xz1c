// -[DLWRuleManager renameDataForFile:toFile:] @ 0x10008acd8
void __cdecl -[DLWRuleManager renameDataForFile:toFile:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  id v8; // x19
  id v9; // x20
  void *v10; // x0
  __int64 v11; // x1
  id v12; // x21
  void *v13; // x23
  void *v14; // x22
  void *v15; // x24
  void *v16; // x23
  NSFileManager *v17; // x24
  _QWORD v18[4]; // [xsp+8h] [xbp-88h] BYREF
  id v19; // [xsp+28h] [xbp-68h]
  id v20; // [xsp+30h] [xbp-60h]
  __int64 *v21; // [xsp+38h] [xbp-58h]
  __int64 v22; // [xsp+40h] [xbp-50h] BYREF
  __int64 *v23; // [xsp+48h] [xbp-48h]
  __int64 v24; // [xsp+50h] [xbp-40h]
  char v25; // [xsp+58h] [xbp-38h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( !-[DLWRuleManager isLoaded](self, "isLoaded") )
    -[DLWRuleManager loadWithFileName:](self, "loadWithFileName:", v6);
  v22 = 0;
  v23 = &v22;
  v24 = 0x2020000000LL;
  v25 = 0;
  v18[0] = _NSConcreteStackBlock;
  v18[1] = 3254779904LL;
  v18[2] = sub_10008AEE0;
  v18[3] = &unk_10071A228;
  v8 = objc_retain(v6);
  v19 = v8;
  v9 = objc_retain(v7);
  v20 = v9;
  v21 = &v22;
  v10 = -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v8, v18);
  if ( (v23[3] & 1) != 0 )
  {
    v12 = objc_retainAutoreleasedReturnValue((id)sub_100161974(v10, v11));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "stringByAppendingString:", CFSTR(".rule")));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "URLByAppendingPathComponent:", v13));
    objc_release(v13);
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "stringByAppendingString:", CFSTR(".rule")));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "URLByAppendingPathComponent:", v15));
    objc_release(v15);
    v17 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    -[NSFileManager moveItemAtURL:toURL:error:](v17, "moveItemAtURL:toURL:error:", v14, v16, 0);
    objc_release(v17);
    objc_release(v16);
    objc_release(v14);
    objc_release(v12);
  }
  objc_release(v20);
  objc_release(v19);
  _Block_object_dispose(&v22, 8);
  objc_release(v9);
  objc_release(v8);
}
