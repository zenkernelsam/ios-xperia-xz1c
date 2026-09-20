// -[DLWRuleManager objectForName:key:] @ 0x10008a914
id __cdecl -[DLWRuleManager objectForName:key:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x20
  id v7; // x22
  id v8; // x19
  id v9; // x20
  id v10; // x21
  _QWORD v12[4]; // [xsp+8h] [xbp-98h] BYREF
  id v13; // [xsp+28h] [xbp-78h]
  id v14; // [xsp+30h] [xbp-70h]
  __int64 *v15; // [xsp+38h] [xbp-68h]
  __int64 v16; // [xsp+40h] [xbp-60h] BYREF
  __int64 *v17; // [xsp+48h] [xbp-58h]
  __int64 v18; // [xsp+50h] [xbp-50h]
  __int64 (__fastcall *v19)(); // [xsp+58h] [xbp-48h]
  __int64 (__fastcall *v20)(); // [xsp+60h] [xbp-40h]
  id v21; // [xsp+68h] [xbp-38h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v16 = 0;
  v17 = &v16;
  v18 = 0x3032000000LL;
  v19 = sub_10008AA4C;
  v20 = sub_10008AA5C;
  v21 = 0;
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_10008AA64;
  v12[3] = &unk_10071A228;
  v8 = objc_retain(v6);
  v13 = v8;
  v9 = objc_retain(v7);
  v14 = v9;
  v15 = &v16;
  -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v8, v12);
  v10 = objc_retain((id)v17[5]);
  objc_release(v14);
  objc_release(v13);
  _Block_object_dispose(&v16, 8);
  objc_release(v21);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v10);
}
