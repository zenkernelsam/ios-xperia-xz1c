// +[NSKeyedUnarchiver safe_unarchiveObjectWithData:objectClass:] @ 0x1000e4c40
id __cdecl +[NSKeyedUnarchiver safe_unarchiveObjectWithData:objectClass:](id a1, SEL a2, id a3, Class a4)
{
  id v4; // x20
  __int64 v5; // x23
  __int64 v6; // x24
  __int64 v7; // x25
  __int64 v8; // x26
  __int64 v9; // x27
  __int64 v10; // x28
  __int64 v11; // x19
  __int64 v12; // x21
  __int64 v13; // x22
  NSSet *v14; // x19
  void *v15; // x21
  __int64 v19; // [xsp+78h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  v6 = objc_opt_class(&OBJC_CLASS___NSArray);
  v7 = objc_opt_class(&OBJC_CLASS___NSString);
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
            v5,
            v6,
            v7,
            v8,
            v9,
            v10,
            v11,
            v12,
            v13,
            objc_opt_class(&OBJC_CLASS___NSNull),
            a4,
            0));
  v19 = 0;
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "safe_unarchivedObjectOfClasses:fromData:error:", v14, v4, &v19));
  objc_release(v4);
  objc_release(v14);
  return objc_autoreleaseReturnValue(v15);
}
