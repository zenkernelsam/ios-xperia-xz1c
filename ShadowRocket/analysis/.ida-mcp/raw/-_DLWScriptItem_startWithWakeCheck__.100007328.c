// -[DLWScriptItem startWithWakeCheck:] @ 0x100007328
void __cdecl -[DLWScriptItem startWithWakeCheck:](DLWScriptItem *self, SEL a2, bool a3)
{
  NSObject *v5; // x21
  _QWORD v6[5]; // [xsp+0h] [xbp-50h] BYREF
  bool v7; // [xsp+28h] [xbp-28h]

  v5 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1000073B4;
  v6[3] = &unk_1007183E8;
  v6[4] = self;
  v7 = a3;
  dispatch_async(v5, v6);
  objc_release(v5);
}
