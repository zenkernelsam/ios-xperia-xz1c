// +[NSKeyedUnarchiver safe_unarchiveObjectWithFile:objectClass:] @ 0x1000e4e90
id __cdecl +[NSKeyedUnarchiver safe_unarchiveObjectWithFile:objectClass:](id a1, SEL a2, id a3, Class a4)
{
  NSData *v6; // x19
  id v7; // x20
  __int64 v8; // x27
  __int64 v9; // x28
  __int64 v10; // x23
  __int64 v11; // x24
  __int64 v12; // x25
  __int64 v13; // x21
  NSSet *v14; // x22
  void *v15; // x21
  id v16; // x23
  __int64 v18; // [xsp+60h] [xbp-80h]
  __int64 v19; // [xsp+68h] [xbp-78h]
  __int64 v20; // [xsp+70h] [xbp-70h]
  id v21; // [xsp+80h] [xbp-60h] BYREF
  id v22; // [xsp+88h] [xbp-58h] BYREF

  v22 = 0;
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSData dataWithContentsOfFile:options:error:](
           &OBJC_CLASS___NSData,
           "dataWithContentsOfFile:options:error:",
           a3,
           0,
           &v22));
  v7 = objc_retain(v22);
  if ( v6 && -[NSData length](v6, "length") )
  {
    v20 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    v19 = objc_opt_class(&OBJC_CLASS___NSArray);
    v18 = objc_opt_class(&OBJC_CLASS___NSString);
    v8 = objc_opt_class(&OBJC_CLASS___NSNumber);
    v9 = objc_opt_class(&OBJC_CLASS___NSData);
    v10 = objc_opt_class(&OBJC_CLASS___NSDate);
    v11 = objc_opt_class(&OBJC_CLASS___NSSet);
    v12 = objc_opt_class(&OBJC_CLASS___NSValue);
    v13 = objc_opt_class(&OBJC_CLASS___NSIndexSet);
    v14 = objc_retainAutoreleasedReturnValue(
            +[NSSet setWithObjects:](
              &OBJC_CLASS___NSSet,
              "setWithObjects:",
              v20,
              v19,
              v18,
              v8,
              v9,
              v10,
              v11,
              v12,
              v13,
              objc_opt_class(&OBJC_CLASS___NSNull),
              a4,
              0));
    v21 = v7;
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "safe_unarchivedObjectOfClasses:fromData:error:", v14, v6, &v21));
    v16 = objc_retain(v21);
    objc_release(v7);
    objc_release(v14);
    v7 = v16;
  }
  else
  {
    v15 = 0;
  }
  objc_release(v6);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v15);
}
