// -[DLWRuleManager store:host:record:] @ 0x100089358
void __cdecl -[DLWRuleManager store:host:record:](DLWRuleManager *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x22
  _QWORD v11[4]; // [xsp+8h] [xbp-58h] BYREF
  id v12; // [xsp+28h] [xbp-38h]
  id v13; // [xsp+30h] [xbp-30h]
  id v14; // [xsp+38h] [xbp-28h]

  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_100089440;
  v11[3] = &unk_10071A198;
  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retain(a5);
  v8 = objc_retain(v14);
  v9 = objc_retain(v13);
  v10 = objc_retain(v12);
  -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v10, v11);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v8);
  objc_release(v9);
  objc_release(v10);
}
