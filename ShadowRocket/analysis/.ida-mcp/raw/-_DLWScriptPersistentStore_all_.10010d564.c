// -[DLWScriptPersistentStore all] @ 0x10010d564
id __cdecl -[DLWScriptPersistentStore all](DLWScriptPersistentStore *self, SEL a2)
{
  void *v3; // x20
  NSUserDefaults *v4; // x19
  NSDictionary *v5; // x21
  id v6; // x19
  _QWORD v8[4]; // [xsp+8h] [xbp-48h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](self, "userDefaults"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSUserDefaults dictionaryRepresentation](v4, "dictionaryRepresentation"));
  objc_release(v4);
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_10010D628;
  v8[3] = &unk_100719130;
  v6 = objc_retain(v3);
  v9 = v6;
  -[NSDictionary enumerateKeysAndObjectsUsingBlock:](v5, "enumerateKeysAndObjectsUsingBlock:", v8);
  objc_release(v9);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
