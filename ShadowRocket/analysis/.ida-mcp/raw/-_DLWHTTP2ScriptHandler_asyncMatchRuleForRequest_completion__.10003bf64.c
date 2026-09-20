// -[DLWHTTP2ScriptHandler asyncMatchRuleForRequest:completion:] @ 0x10003bf64
void __cdecl -[DLWHTTP2ScriptHandler asyncMatchRuleForRequest:completion:](
        DLWHTTP2ScriptHandler *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x20
  id v7; // x21
  DLWHTTP2RuleMatcher *v8; // x22
  OS_dispatch_queue *v9; // x23
  NSNumber *v10; // x24
  DLWHTTP2RuleMatcher *v11; // x22
  NSString *v12; // x21
  id v13; // x19
  DLWHTTP2RuleMatcher *v14; // x20
  _QWORD v15[5]; // [xsp+8h] [xbp-68h] BYREF
  id v16; // [xsp+30h] [xbp-40h]
  id v17; // [xsp+38h] [xbp-38h]

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_alloc(&OBJC_CLASS___DLWHTTP2RuleMatcher);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ScriptHandler queue](self, "queue"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ScriptHandler uuid](self, "uuid"));
  v11 = -[DLWHTTP2RuleMatcher initWithRequest:queue:uuid:](v8, "initWithRequest:queue:uuid:", v7, v9, v10);
  objc_release(v7);
  objc_release(v10);
  objc_release(v9);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ScriptHandler destIP](self, "destIP"));
  -[DLWHTTP2RuleMatcher setDestIP:](v11, "setDestIP:", v12);
  objc_release(v12);
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_10003C0BC;
  v15[3] = &unk_100719410;
  v15[4] = self;
  v16 = v11;
  v17 = v6;
  v13 = objc_retain(v6);
  v14 = objc_retain(v11);
  -[DLWHTTP2RuleMatcher asyncMatchRuleWithBlock:](v14, "asyncMatchRuleWithBlock:", v15);
  objc_release(v17);
  objc_release(v16);
  objc_release(v13);
  objc_release(v14);
}
