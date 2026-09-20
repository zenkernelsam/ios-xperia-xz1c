// -[DLWScriptRocket setGlobalRouting:] @ 0x1001b4b94
void __cdecl -[DLWScriptRocket setGlobalRouting:](DLWScriptRocket *self, SEL a2, id a3)
{
  id v3; // x21
  NSArray *v4; // x19
  void *v5; // x20
  id v6; // x23
  void *v7; // x21
  id v8; // x23
  id v9; // x22
  DLWRoutingManager *v10; // x22
  _QWORD v11[4]; // [xsp+8h] [xbp-58h] BYREF

  v11[0] = CFSTR("Config");
  v11[1] = CFSTR("Direct");
  v11[2] = CFSTR("Proxy");
  v11[3] = CFSTR("Scene");
  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v11, 4));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "capitalizedString"));
  objc_release(v3);
  if ( -[NSArray containsObject:](v4, "containsObject:", v5) )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "stringForKey:", CFSTR("group.com.liguangming.GlobalRoutingMethod")));
    objc_release(v6);
    if ( ((unsigned int)objc_msgSend(v5, "isEqualToString:", v7) & 1) == 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
      objc_msgSend(v8, "setObject:forKey:", v5, CFSTR("group.com.liguangming.GlobalRoutingMethod"));
      objc_release(v8);
      v9 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
      objc_msgSend(v9, "synchronize");
      objc_release(v9);
      v10 = objc_retainAutoreleasedReturnValue(+[DLWRoutingManager sharedInstance](&OBJC_CLASS___DLWRoutingManager, "sharedInstance"));
      -[DLWRoutingManager reloadWithBlock:](v10, "reloadWithBlock:", &stru_10071D8B8);
      objc_release(v10);
    }
    objc_release(v7);
  }
  objc_release(v5);
  objc_release(v4);
}
