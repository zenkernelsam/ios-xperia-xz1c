// -[DLWHTTP2RuleMatcher resolveHostAndMatchRulesWithResult:block:] @ 0x1000a8278
void __cdecl -[DLWHTTP2RuleMatcher resolveHostAndMatchRulesWithResult:block:](
        DLWHTTP2RuleMatcher *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x21
  id v7; // x22
  DLWHTTP2RuleMatcher *v8; // x20
  DLWDNSTunnel *v9; // x19
  id v10; // x23
  OS_dispatch_queue *v11; // x24
  id v12; // x22
  id v13; // x21
  DLWHTTP2RuleMatcher *v14; // x20
  _QWORD v15[4]; // [xsp+8h] [xbp-68h] BYREF
  id v16; // [xsp+28h] [xbp-48h]
  id v17; // [xsp+30h] [xbp-40h]
  id v18; // [xsp+38h] [xbp-38h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retain(self);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher finalHost](v8, "finalHost"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher queue](v8, "queue"));
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_1000A83C8;
  v15[3] = &unk_10071A6A0;
  v16 = v8;
  v17 = v6;
  v18 = v7;
  v12 = objc_retain(v7);
  v13 = objc_retain(v6);
  v14 = objc_retain(v8);
  -[DLWDNSTunnel lookup:queue:block:](v9, "lookup:queue:block:", v10, v11, v15);
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  objc_release(v18);
  objc_release(v17);
  objc_release(v16);
  objc_release(v12);
  objc_release(v13);
  objc_release(v14);
}
