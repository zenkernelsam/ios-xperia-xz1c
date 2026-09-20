// -[DLWHTTP2ScriptHandler executeResponseScriptForResponse:request:completion:] @ 0x10003c720
id __cdecl -[DLWHTTP2ScriptHandler executeResponseScriptForResponse:request:completion:](
        DLWHTTP2ScriptHandler *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  void *v11; // x22
  id v12; // x23
  void *v13; // x24
  void *v14; // x26
  void *v15; // x27
  void *v16; // x26
  void *v17; // x27
  void *v18; // x28
  OS_dispatch_queue *v19; // x27
  void *v20; // x25
  _QWORD v22[4]; // [xsp+0h] [xbp-80h] BYREF
  id v23; // [xsp+20h] [xbp-60h]
  id v24; // [xsp+28h] [xbp-58h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "fullURL"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ScriptHandler responseScriptForURL:](self, "responseScriptForURL:", v11));
  if ( v12 )
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "toScriptMessageWithScript:", v12));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "uuid"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "stringValue"));
    objc_msgSend(v13, "setId:", v15);
    objc_release(v15);
    objc_release(v14);
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "toScriptMessageWithScript:", v12));
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "uuid"));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "stringValue"));
    objc_msgSend(v16, "setId:", v18);
    objc_release(v18);
    objc_release(v17);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ScriptHandler queue](self, "queue"));
    v22[0] = _NSConcreteStackBlock;
    v22[1] = 3254779904LL;
    v22[2] = sub_10003C958;
    v22[3] = &unk_100719470;
    v23 = objc_retain(v8);
    v24 = objc_retain(v10);
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "evaluateWithQueue:request:response:done:", v19, v16, v13, v22));
    objc_release(v24);
    objc_release(v23);
    objc_release(v19);
    objc_release(v16);
    objc_release(v13);
  }
  else
  {
    (*((void (__fastcall **)(id, id))v10 + 2))(v10, v8);
    v20 = 0;
  }
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v20);
}
