// -[DLWRuleManager batchStoreHosts:name:] @ 0x100089984
void __cdecl -[DLWRuleManager batchStoreHosts:name:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  _QWORD v8[4]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+20h] [xbp-30h]
  id v10; // [xsp+28h] [xbp-28h]

  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_100089A3C;
  v8[3] = &unk_10071A0F8;
  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v6 = objc_retain(v10);
  v7 = objc_retain(v9);
  -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v6, v8);
  objc_release(v10);
  objc_release(v9);
  objc_release(v6);
  objc_release(v7);
}
