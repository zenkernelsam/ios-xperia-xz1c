// -[DLWRuleManager store:ipcidr:policy:section:] @ 0x100089518
void __cdecl -[DLWRuleManager store:ipcidr:policy:section:](
        DLWRuleManager *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int64 a5,
        unsigned __int16 a6)
{
  id v10; // x19
  id v11; // x20
  _QWORD v12[4]; // [xsp+0h] [xbp-70h] BYREF
  id v13; // [xsp+20h] [xbp-50h]
  id v14; // [xsp+28h] [xbp-48h]
  unsigned __int64 v15; // [xsp+30h] [xbp-40h]
  unsigned __int16 v16; // [xsp+38h] [xbp-38h]

  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_1000895E8;
  v12[3] = &unk_10071A1C8;
  v13 = objc_retain(a3);
  v14 = objc_retain(a4);
  v15 = a5;
  v16 = a6;
  v10 = objc_retain(v14);
  v11 = objc_retain(v13);
  -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v11, v12);
  objc_release(v14);
  objc_release(v13);
  objc_release(v10);
  objc_release(v11);
}
