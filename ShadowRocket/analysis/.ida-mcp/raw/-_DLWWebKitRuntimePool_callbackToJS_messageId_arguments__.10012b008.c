// -[DLWWebKitRuntimePool callbackToJS:messageId:arguments:] @ 0x10012b008
void __cdecl -[DLWWebKitRuntimePool callbackToJS:messageId:arguments:](
        DLWWebKitRuntimePool *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x21
  id v9; // x24
  NSData *v10; // x19
  void *v11; // x20
  NSString *v12; // x23
  OS_dispatch_queue *v13; // x24
  NSString *v14; // x22
  id v15; // x21
  _QWORD block[5]; // [xsp+18h] [xbp-68h] BYREF
  id v17; // [xsp+40h] [xbp-40h]
  id v18; // [xsp+48h] [xbp-38h]

  v8 = objc_retain(a4);
  v9 = objc_retain(a3);
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSJSONSerialization dataWithJSONObject:options:error:](
            &OBJC_CLASS___NSJSONSerialization,
            "dataWithJSONObject:options:error:",
            a5,
            0,
            0));
  v11 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v10, 4);
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("jsbCallbackFromNative('%@', %@);"),
            v9,
            v11));
  objc_release(v9);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10012B16C;
  block[3] = &unk_100718890;
  block[4] = self;
  v17 = v8;
  v18 = v12;
  v14 = objc_retain(v12);
  v15 = objc_retain(v8);
  dispatch_async((dispatch_queue_t)v13, block);
  objc_release(v13);
  objc_release(v18);
  objc_release(v17);
  objc_release(v14);
  objc_release(v15);
  objc_release(v11);
  objc_release(v10);
}
