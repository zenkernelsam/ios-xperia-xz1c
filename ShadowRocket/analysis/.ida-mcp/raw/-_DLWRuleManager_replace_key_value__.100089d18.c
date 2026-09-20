// -[DLWRuleManager replace:key:value:] @ 0x100089d18
void __cdecl -[DLWRuleManager replace:key:value:](DLWRuleManager *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x22
  id v9; // x20
  id v10; // x20
  id v11; // x22
  id v12; // x19
  _QWORD v13[5]; // [xsp+0h] [xbp-60h] BYREF
  id v14; // [xsp+28h] [xbp-38h]
  id v15; // [xsp+30h] [xbp-30h]
  id v16; // [xsp+38h] [xbp-28h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_100089E08;
  v13[3] = &unk_10071A1F8;
  v13[4] = self;
  v14 = objc_retain(a5);
  v15 = v8;
  v16 = v9;
  v10 = objc_retain(v9);
  v11 = objc_retain(v8);
  v12 = objc_retain(v14);
  -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v11, v13);
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v10);
  objc_release(v11);
  objc_release(v12);
}
