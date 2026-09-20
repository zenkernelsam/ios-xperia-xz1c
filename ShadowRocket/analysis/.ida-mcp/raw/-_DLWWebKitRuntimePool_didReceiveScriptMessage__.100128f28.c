// -[DLWWebKitRuntimePool didReceiveScriptMessage:] @ 0x100128f28
void __cdecl -[DLWWebKitRuntimePool didReceiveScriptMessage:](DLWWebKitRuntimePool *self, SEL a2, id a3)
{
  id v4; // x22
  void *v5; // x19
  void *v6; // x21
  __int64 v7; // x0
  char isKindOfClass; // w22
  OS_dispatch_queue *v9; // x21
  void *v10; // x0
  _QWORD v11[5]; // [xsp+0h] [xbp-50h] BYREF
  id v12; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
  objc_release(v4);
  if ( !(unsigned int)objc_msgSend(v6, "isEqualToString:", CFSTR("jsbridge")) )
  {
    v10 = v6;
    goto LABEL_5;
  }
  v7 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  isKindOfClass = objc_opt_isKindOfClass(v5, v7);
  objc_release(v6);
  if ( (isKindOfClass & 1) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool queue](self, "queue"));
    v11[0] = _NSConcreteStackBlock;
    v11[1] = 3254779904LL;
    v11[2] = sub_100129044;
    v11[3] = &unk_1007186A0;
    v11[4] = self;
    v12 = objc_retain(v5);
    dispatch_async((dispatch_queue_t)v9, v11);
    objc_release(v9);
    v10 = v12;
LABEL_5:
    objc_release(v10);
  }
  objc_release(v5);
}
