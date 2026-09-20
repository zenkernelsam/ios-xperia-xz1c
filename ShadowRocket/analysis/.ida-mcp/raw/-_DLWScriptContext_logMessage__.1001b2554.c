// -[DLWScriptContext logMessage:] @ 0x1001b2554
void __cdecl -[DLWScriptContext logMessage:](DLWScriptContext *self, SEL a2, id a3)
{
  id v4; // x21
  void *v5; // x20
  OS_dispatch_queue *v6; // x21
  id v7; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v9; // [xsp+28h] [xbp-38h]
  DLWScriptContext *v10; // [xsp+30h] [xbp-30h]
  char *v11; // [xsp+38h] [xbp-28h]
  char v12; // [xsp+70h] [xbp+10h] BYREF

  v11 = &v12;
  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithFormat:arguments:", v4, &v12);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptContext queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001B2630;
  block[3] = &unk_1007186A0;
  v9 = v5;
  v10 = self;
  v7 = objc_retain(v5);
  dispatch_async((dispatch_queue_t)v6, block);
  objc_release(v6);
  objc_release(v9);
  objc_release(v7);
}
