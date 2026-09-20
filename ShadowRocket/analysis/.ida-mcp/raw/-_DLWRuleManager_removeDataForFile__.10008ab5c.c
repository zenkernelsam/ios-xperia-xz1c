// -[DLWRuleManager removeDataForFile:] @ 0x10008ab5c
void __cdecl -[DLWRuleManager removeDataForFile:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x20
  id v5; // x20
  _QWORD v6[4]; // [xsp+8h] [xbp-38h] BYREF
  id v7; // [xsp+28h] [xbp-18h]

  v4 = objc_retain(a3);
  if ( !-[DLWRuleManager isLoaded](self, "isLoaded") )
    -[DLWRuleManager loadWithFileName:](self, "loadWithFileName:", v4);
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10008AC00;
  v6[3] = &unk_10071A258;
  v7 = v4;
  v5 = objc_retain(v4);
  -[DLWRuleManager queryWithName:block:](self, "queryWithName:block:", v5, v6);
  objc_release(v7);
  objc_release(v5);
}
