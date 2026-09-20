// -[DLWScriptPersistentStore init] @ 0x10010d0bc
DLWScriptPersistentStore *__cdecl -[DLWScriptPersistentStore init](DLWScriptPersistentStore *self, SEL a2)
{
  DLWScriptPersistentStore *v2; // x19
  id v3; // x20
  NSUserDefaults *v4; // x20
  unsigned __int8 v5; // w21
  NSUserDefaults *v6; // x20
  void *v7; // x20
  void *v8; // x21
  DLWScriptPersistentStore *v9; // x22
  NSUserDefaults *v10; // x22
  _QWORD v12[4]; // [xsp+8h] [xbp-58h] BYREF
  id v13; // [xsp+28h] [xbp-38h]
  objc_super v14; // [xsp+30h] [xbp-30h] BYREF

  v14.receiver = self;
  v14.super_class = (Class)&OBJC_CLASS___DLWScriptPersistentStore;
  v2 = -[DLWScriptPersistentStore init](&v14, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    -[DLWScriptPersistentStore setUserDefaults:](v2, "setUserDefaults:", v3);
    objc_release(v3);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](v2, "userDefaults"));
    v5 = -[NSUserDefaults boolForKey:](v4, "boolForKey:", CFSTR("com.liguangming.Shadowrocket.persistentStore"));
    objc_release(v4);
    if ( (v5 & 1) == 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](v2, "userDefaults"));
      -[NSUserDefaults setBool:forKey:](v6, "setBool:forKey:", 1, CFSTR("com.liguangming.Shadowrocket.persistentStore"));
      objc_release(v6);
      v7 = objc_msgSend(
             objc_alloc((Class)&OBJC_CLASS___NSUserDefaults),
             "initWithSuiteName:",
             CFSTR("com.liguangming.Shadowrocket.persistentStore"));
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "persistentDomainForName:", CFSTR("com.liguangming.Shadowrocket.persistentStore")));
      if ( objc_msgSend(v8, "count") )
      {
        v12[0] = _NSConcreteStackBlock;
        v12[1] = 3254779904LL;
        v12[2] = sub_10010D260;
        v12[3] = &unk_100719130;
        v9 = objc_retain(v2);
        v13 = v9;
        objc_msgSend(v8, "enumerateKeysAndObjectsUsingBlock:", v12);
        v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](v9, "userDefaults"));
        -[NSUserDefaults synchronize](v10, "synchronize");
        objc_release(v10);
        objc_msgSend(v7, "removePersistentDomainForName:", CFSTR("com.liguangming.Shadowrocket.persistentStore"));
        objc_msgSend(v7, "synchronize");
        objc_release(v13);
      }
      objc_release(v8);
      objc_release(v7);
    }
  }
  return v2;
}
