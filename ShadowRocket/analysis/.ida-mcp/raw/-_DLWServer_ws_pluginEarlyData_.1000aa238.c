// -[DLWServer ws_pluginEarlyData] @ 0x1000aa238
id __cdecl -[DLWServer ws_pluginEarlyData](DLWServer *self, SEL a2)
{
  id v3; // x0
  void *v4; // x8
  void *v5; // x0
  id v6; // x19
  _QWORD v8[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v9; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v10; // [xsp+38h] [xbp-38h]
  __int64 v11; // [xsp+40h] [xbp-30h]
  __int64 (__fastcall *v12)(); // [xsp+48h] [xbp-28h]
  __int64 (__fastcall *v13)(); // [xsp+50h] [xbp-20h]
  id v14; // [xsp+58h] [xbp-18h]

  v9 = 0;
  v10 = &v9;
  v11 = 0x3032000000LL;
  v12 = sub_1000AA148;
  v13 = sub_1000AA158;
  v14 = 0;
  v3 = objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, &unk_100801541));
  v4 = (void *)v10[5];
  v10[5] = (__int64)v3;
  objc_release(v4);
  v5 = (void *)v10[5];
  if ( !v5 )
  {
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_1000AA33C;
    v8[3] = &unk_100718970;
    v8[4] = self;
    v8[5] = &v9;
    -[DLWServer performBlock:](self, "performBlock:", v8);
    v5 = (void *)v10[5];
  }
  v6 = objc_retain(v5);
  _Block_object_dispose(&v9, 8);
  objc_release(v14);
  return objc_autoreleaseReturnValue(v6);
}
