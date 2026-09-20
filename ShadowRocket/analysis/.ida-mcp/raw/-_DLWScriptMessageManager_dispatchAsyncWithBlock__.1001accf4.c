// -[DLWScriptMessageManager dispatchAsyncWithBlock:] @ 0x1001accf4
void __cdecl -[DLWScriptMessageManager dispatchAsyncWithBlock:](DLWScriptMessageManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSObject *v5; // x21
  id v6; // x19
  _QWORD v7[5]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  v5 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1001ACDA4;
  v7[3] = &unk_100718418;
  v7[4] = self;
  v8 = v4;
  v6 = objc_retain(v4);
  dispatch_async(v5, v7);
  objc_release(v5);
  objc_release(v8);
  objc_release(v6);
}
