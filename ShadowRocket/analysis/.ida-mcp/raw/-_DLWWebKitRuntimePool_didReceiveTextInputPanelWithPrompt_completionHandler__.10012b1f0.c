// -[DLWWebKitRuntimePool didReceiveTextInputPanelWithPrompt:completionHandler:] @ 0x10012b1f0
void __cdecl -[DLWWebKitRuntimePool didReceiveTextInputPanelWithPrompt:completionHandler:](
        DLWWebKitRuntimePool *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  void *v7; // x20
  id v8; // x21
  __int64 v9; // x0
  void *v10; // x23
  void *v11; // x24
  void *v12; // x23
  id v13; // x25
  _QWORD *v14; // x23
  OS_dispatch_queue *v15; // x26
  _QWORD *v16; // x22
  id v17; // x23
  _QWORD block[4]; // [xsp+8h] [xbp-C8h] BYREF
  id v19; // [xsp+28h] [xbp-A8h]
  DLWWebKitRuntimePool *v20; // [xsp+30h] [xbp-A0h]
  id v21; // [xsp+38h] [xbp-98h]
  void *v22; // [xsp+40h] [xbp-90h]
  _QWORD v23[4]; // [xsp+48h] [xbp-88h] BYREF
  id v24; // [xsp+68h] [xbp-68h]

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "dataUsingEncoding:", 4));
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSJSONSerialization JSONObjectWithData:options:error:](
           &OBJC_CLASS___NSJSONSerialization,
           "JSONObjectWithData:options:error:",
           v7,
           0,
           0));
  v9 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v8, v9) & 1) != 0 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("method")));
    v11 = objc_msgSend(v10, "integerValue");
    objc_release(v10);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("params")));
    v13 = objc_retainAutoreleasedReturnValue((id)sub_100129DD8());
    objc_release(v12);
    v23[0] = _NSConcreteStackBlock;
    v23[1] = 3254779904LL;
    v23[2] = sub_10012B400;
    v23[3] = &unk_10071BD70;
    v24 = objc_retain(v6);
    v14 = objc_retainBlock(v23);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10012B4AC;
    block[3] = &unk_100719160;
    v21 = v14;
    v22 = v11;
    v19 = v13;
    v20 = self;
    v16 = objc_retain(v14);
    v17 = objc_retain(v13);
    dispatch_async((dispatch_queue_t)v15, block);
    objc_release(v15);
    objc_release(v21);
    objc_release(v19);
    objc_release(v16);
    objc_release(v24);
    objc_release(v17);
  }
  else
  {
    (*((void (__fastcall **)(id, _QWORD))v6 + 2))(v6, 0);
  }
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}
