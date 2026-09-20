// +[DLWTunnelControlMessage requestDataWithAction:payload:messageId:] @ 0x1001dc1d8 size=0x188
id __cdecl +[DLWTunnelControlMessage requestDataWithAction:payload:messageId:](id a1, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  NSNumber *v11; // x24
  NSDictionary *v12; // x25
  void *v13; // x23
  void *v14; // x22
  _QWORD v16[3]; // [xsp+8h] [xbp-78h] BYREF
  _QWORD v17[3]; // [xsp+20h] [xbp-60h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  if ( objc_msgSend(v8, "length") && objc_msgSend(v10, "length") )
  {
    v16[0] = CFSTR("version");
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInteger:](&OBJC_CLASS___NSNumber, "numberWithInteger:", 1));
    v17[0] = v11;
    v17[1] = v10;
    v16[1] = CFSTR("id");
    v16[2] = CFSTR("action");
    v17[2] = v8;
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v17,
              v16,
              3));
    v13 = -[NSDictionary mutableCopy](v12, "mutableCopy");
    objc_release(v12);
    objc_release(v11);
    if ( v9 )
      objc_msgSend(v13, "setObject:forKeyedSubscript:", v9, CFSTR("payload"));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "dataWithObject:", v13));
    objc_release(v13);
  }
  else
  {
    v14 = 0;
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v14);
}