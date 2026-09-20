// +[DLWTunnelControlMessage errorDataWithAction:messageId:error:] @ 0x1001dc518 size=0x1a4
id __cdecl +[DLWTunnelControlMessage errorDataWithAction:messageId:error:](id a1, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  __CFString *v10; // x21
  NSNumber *v11; // x23
  NSNumber *v12; // x0
  NSNumber *v13; // x24
  const __CFString *v14; // x8
  NSDictionary *v15; // x25
  void *v16; // x22
  _QWORD v18[5]; // [xsp+8h] [xbp-98h] BYREF
  _QWORD v19[5]; // [xsp+30h] [xbp-70h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = (__CFString *)objc_retain(a5);
  if ( objc_msgSend(v8, "length") && objc_msgSend(v9, "length") )
  {
    v18[0] = CFSTR("version");
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInteger:](&OBJC_CLASS___NSNumber, "numberWithInteger:", 1));
    v19[0] = v11;
    v19[1] = v9;
    v18[1] = CFSTR("id");
    v18[2] = CFSTR("action");
    v19[2] = v8;
    v18[3] = CFSTR("ok");
    v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
    v13 = v12;
    v14 = CFSTR("error");
    v18[4] = CFSTR("error");
    if ( v10 )
      v14 = v10;
    v19[3] = v12;
    v19[4] = v14;
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v19,
              v18,
              5));
    objc_release(v13);
    objc_release(v11);
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "dataWithObject:", v15));
    objc_release(v15);
  }
  else
  {
    v16 = 0;
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v16);
}