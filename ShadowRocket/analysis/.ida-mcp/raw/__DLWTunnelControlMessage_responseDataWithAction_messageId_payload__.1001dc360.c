// +[DLWTunnelControlMessage responseDataWithAction:messageId:payload:] @ 0x1001dc360 size=0x1b8
id __cdecl +[DLWTunnelControlMessage responseDataWithAction:messageId:payload:](id a1, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  NSNumber *v11; // x24
  NSNumber *v12; // x25
  NSDictionary *v13; // x26
  void *v14; // x23
  void *v15; // x22
  _QWORD v17[4]; // [xsp+8h] [xbp-88h] BYREF
  _QWORD v18[4]; // [xsp+28h] [xbp-68h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  if ( objc_msgSend(v8, "length") && objc_msgSend(v9, "length") )
  {
    v17[0] = CFSTR("version");
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInteger:](&OBJC_CLASS___NSNumber, "numberWithInteger:", 1));
    v18[0] = v11;
    v18[1] = v9;
    v17[1] = CFSTR("id");
    v17[2] = CFSTR("action");
    v18[2] = v8;
    v17[3] = CFSTR("ok");
    v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v18[3] = v12;
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v18,
              v17,
              4));
    v14 = -[NSDictionary mutableCopy](v13, "mutableCopy");
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
    if ( v10 )
      objc_msgSend(v14, "setObject:forKeyedSubscript:", v10, CFSTR("payload"));
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "dataWithObject:", v14));
    objc_release(v14);
  }
  else
  {
    v15 = 0;
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v15);
}