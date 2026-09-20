// -[DLWWebKitRuntime evaluateJavaScript:completionHandler:] @ 0x1001277ec
void __cdecl -[DLWWebKitRuntime evaluateJavaScript:completionHandler:](DLWWebKitRuntime *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+30h] [xbp-30h]
  id v9; // [xsp+38h] [xbp-28h]

  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001278A8;
  block[3] = &unk_10071AEA0;
  block[4] = self;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v5 = objc_retain(v9);
  v6 = objc_retain(v8);
  dispatch_async((dispatch_queue_t)&_dispatch_main_q, block);
  objc_release(v9);
  objc_release(v8);
  objc_release(v5);
  objc_release(v6);
}
