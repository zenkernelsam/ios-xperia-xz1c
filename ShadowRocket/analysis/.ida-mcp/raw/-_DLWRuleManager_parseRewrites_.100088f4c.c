// -[DLWRuleManager parseRewrites] @ 0x100088f4c
void __cdecl -[DLWRuleManager parseRewrites](DLWRuleManager *self, SEL a2)
{
  void *v3; // x21
  id v4; // x19
  id v5; // x21
  id v6; // x22
  _QWORD v7[5]; // [xsp+18h] [xbp-58h] BYREF
  id v8; // [xsp+40h] [xbp-30h]
  id v9; // [xsp+48h] [xbp-28h]

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("urlrewrite")));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_100089068;
  v7[3] = &unk_10071A168;
  v7[4] = self;
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSSet setWithObjects:](
           &OBJC_CLASS___NSSet,
           "setWithObjects:",
           CFSTR("302"),
           CFSTR("307"),
           CFSTR("HEADER"),
           0));
  v9 = v3;
  v5 = objc_retain(v3);
  v6 = objc_retain(v8);
  objc_msgSend(v4, "enumerateLinesUsingBlock:", v7);
  -[DLWRuleManager setUrlRewrites:](self, "setUrlRewrites:", v5);
  objc_release(v9);
  objc_release(v8);
  objc_release(v5);
  objc_release(v6);
  objc_release(v4);
}
