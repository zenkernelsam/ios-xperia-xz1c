// -[DLWHTTP2ScriptHandler executeRequestScriptForRequest:completion:] @ 0x10003c498
id __cdecl -[DLWHTTP2ScriptHandler executeRequestScriptForRequest:completion:](
        DLWHTTP2ScriptHandler *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x21
  id v9; // x22
  void *v10; // x23
  void *v11; // x25
  void *v12; // x26
  DLWHTTP2ScriptHandler *v13; // x25
  OS_dispatch_queue *v14; // x24
  DLWHTTP2ScriptHandler *v15; // x26
  void *v16; // x25
  _QWORD v18[4]; // [xsp+8h] [xbp-78h] BYREF
  id v19; // [xsp+28h] [xbp-58h]
  id v20; // [xsp+30h] [xbp-50h]
  id v21; // [xsp+38h] [xbp-48h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "fullURL"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ScriptHandler requestScriptForURL:](self, "requestScriptForURL:", v8));
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "toScriptMessageWithScript:", v9));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "stringValue"));
    objc_msgSend(v10, "setId:", v12);
    objc_release(v12);
    objc_release(v11);
    v13 = objc_retain(self);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ScriptHandler queue](v13, "queue"));
    v18[0] = _NSConcreteStackBlock;
    v18[1] = 3254779904LL;
    v18[2] = sub_10003C67C;
    v18[3] = &unk_100719440;
    v21 = objc_retain(v7);
    v19 = v13;
    v20 = objc_retain(v6);
    v15 = objc_retain(v13);
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "evaluateWithQueue:request:response:done:", v14, v10, 0, v18));
    objc_release(v20);
    objc_release(v19);
    objc_release(v21);
    objc_release(v15);
    objc_release(v14);
    objc_release(v10);
  }
  else
  {
    (*((void (__fastcall **)(id, id, _QWORD))v7 + 2))(v7, v6, 0);
    v16 = 0;
  }
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v16);
}
