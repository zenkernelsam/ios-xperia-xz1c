// -[DLWScriptPersistentStore clear] @ 0x10010d6bc
void __cdecl -[DLWScriptPersistentStore clear](DLWScriptPersistentStore *self, SEL a2)
{
  NSUserDefaults *v3; // x20
  NSDictionary *v4; // x21
  NSUserDefaults *v5; // x19
  _QWORD v6[5]; // [xsp+8h] [xbp-48h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](self, "userDefaults"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSUserDefaults dictionaryRepresentation](v3, "dictionaryRepresentation"));
  objc_release(v3);
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10010D770;
  v6[3] = &unk_100719130;
  v6[4] = self;
  -[NSDictionary enumerateKeysAndObjectsUsingBlock:](v4, "enumerateKeysAndObjectsUsingBlock:", v6);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](self, "userDefaults"));
  -[NSUserDefaults synchronize](v5, "synchronize");
  objc_release(v5);
  objc_release(v4);
}
