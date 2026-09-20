// -[DLWProxyStream lookupWithPendingData:] @ 0x10019460c
void __cdecl -[DLWProxyStream lookupWithPendingData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x19
  _QWORD v6[4]; // [xsp+8h] [xbp-58h] BYREF
  id v7; // [xsp+28h] [xbp-38h]
  id v8; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  objc_initWeak(&location, self);
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1001946E4;
  v6[3] = &unk_10071D508;
  objc_copyWeak(&v8, &location);
  v5 = objc_retain(v4);
  v7 = v5;
  -[DLWScriptStream asyncMatchRuleWithBlock:](self, "asyncMatchRuleWithBlock:", v6);
  objc_release(v7);
  objc_destroyWeak(&v8);
  objc_destroyWeak(&location);
  objc_release(v5);
}
