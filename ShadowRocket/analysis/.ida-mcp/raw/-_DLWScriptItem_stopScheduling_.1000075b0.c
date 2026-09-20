// -[DLWScriptItem stopScheduling] @ 0x1000075b0
void __cdecl -[DLWScriptItem stopScheduling](DLWScriptItem *self, SEL a2)
{
  OS_dispatch_semaphore *v3; // x20
  OS_dispatch_semaphore *v4; // x20
  _QWORD *v5; // x19
  NSObject *v6; // x20
  _QWORD v7[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem lock](self, "lock"));
  dispatch_semaphore_wait((dispatch_semaphore_t)v3, 0xFFFFFFFFFFFFFFFFLL);
  objc_release(v3);
  -[DLWScriptItem setSchedulingEnabled:](self, "setSchedulingEnabled:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem lock](self, "lock"));
  dispatch_semaphore_signal((dispatch_semaphore_t)v4);
  objc_release(v4);
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1000076A8;
  v7[3] = &unk_100718448;
  v7[4] = self;
  v5 = objc_retainBlock(v7);
  if ( +[DLWScriptItem isOnScriptQueue](&OBJC_CLASS___DLWScriptItem, "isOnScriptQueue") )
  {
    ((void (__fastcall *)(_QWORD *))v5[2])(v5);
  }
  else
  {
    v6 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    dispatch_async(v6, v5);
    objc_release(v6);
  }
  objc_release(v5);
}
