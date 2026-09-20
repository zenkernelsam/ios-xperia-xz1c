// -[DLWScriptMessageManager executeNextTaskIfNeeded] @ 0x1001ace90
void __cdecl -[DLWScriptMessageManager executeNextTaskIfNeeded](DLWScriptMessageManager *self, SEL a2)
{
  NSObject *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001ACF0C;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async(v3, block);
  objc_release(v3);
}
