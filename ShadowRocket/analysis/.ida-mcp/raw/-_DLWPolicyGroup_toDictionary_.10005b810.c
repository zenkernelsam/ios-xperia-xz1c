// -[DLWPolicyGroup toDictionary] @ 0x10005b810
id __cdecl -[DLWPolicyGroup toDictionary](DLWPolicyGroup *self, SEL a2)
{
  id v3; // x22
  NSString *v4; // x0
  NSString *v5; // x20
  const __CFString *v6; // x8
  NSString *v7; // x0
  NSString *v8; // x21
  const __CFString *v9; // x8
  id v10; // x10
  NSString *v11; // x22
  unsigned int v12; // w0
  const __CFString *v13; // x8
  NSNumber *v14; // x24
  NSNumber *v15; // x25
  NSString *v16; // x0
  NSString *v17; // x26
  const __CFString *v18; // x8
  id v19; // x27
  const __CFString *v20; // x0
  __CFString *v21; // x28
  const __CFString *v22; // x8
  NSDictionary *v23; // x19
  NSDictionary *v24; // x23
  id v26; // [xsp+8h] [xbp-108h]
  _QWORD v27[6]; // [xsp+10h] [xbp-100h] BYREF
  _QWORD v28[6]; // [xsp+40h] [xbp-D0h] BYREF
  _QWORD v29[4]; // [xsp+70h] [xbp-A0h] BYREF
  _QWORD v30[4]; // [xsp+90h] [xbp-80h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup usedItems](self, "usedItems"));
  v29[0] = CFSTR("name");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup name](self, "name"));
  v5 = v4;
  if ( v4 )
    v6 = (const __CFString *)v4;
  else
    v6 = &stru_100735290;
  v30[0] = v6;
  v29[1] = CFSTR("type");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup type](self, "type"));
  v8 = v7;
  v9 = CFSTR("select");
  if ( v7 )
    v9 = (const __CFString *)v7;
  v10 = (id)__NSArray0__;
  if ( v3 )
    v10 = v3;
  v30[1] = v9;
  v30[2] = v10;
  v29[2] = CFSTR("items");
  v29[3] = CFSTR("parameters");
  v26 = v3;
  v27[0] = CFSTR("policy-select-name");
  v11 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedName](self, "selectedName"));
  v28[0] = v11;
  v27[1] = CFSTR("use");
  v12 = -[DLWPolicyGroup isUse](self, "isUse");
  v13 = CFSTR("false");
  if ( v12 )
    v13 = CFSTR("true");
  v28[1] = v13;
  v27[2] = CFSTR("timeout");
  v14 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithInt:](
            &OBJC_CLASS___NSNumber,
            "numberWithInt:",
            -[DLWPolicyGroup timeout](self, "timeout")));
  v28[2] = v14;
  v27[3] = CFSTR("interval");
  v15 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithInt:](
            &OBJC_CLASS___NSNumber,
            "numberWithInt:",
            -[DLWPolicyGroup interval](self, "interval")));
  v28[3] = v15;
  v27[4] = CFSTR("policy-regex-filter");
  v16 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup regex](self, "regex"));
  v17 = v16;
  if ( v16 )
    v18 = (const __CFString *)v16;
  else
    v18 = &stru_100735290;
  v28[4] = v18;
  v27[5] = CFSTR("url");
  v19 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup URL](self, "URL"));
  v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "absoluteString"));
  v21 = (__CFString *)v20;
  if ( v20 )
    v22 = v20;
  else
    v22 = &stru_100735290;
  v28[5] = v22;
  v23 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v28,
            v27,
            6));
  v30[3] = v23;
  v24 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v30,
            v29,
            4));
  objc_release(v23);
  objc_release(v21);
  objc_release(v19);
  objc_release(v17);
  objc_release(v15);
  objc_release(v14);
  objc_release(v11);
  objc_release(v8);
  objc_release(v5);
  objc_release(v26);
  return objc_autoreleaseReturnValue(v24);
}
