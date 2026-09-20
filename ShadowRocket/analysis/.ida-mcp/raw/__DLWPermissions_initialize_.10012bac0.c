// +[DLWPermissions initialize] @ 0x10012bac0
void __cdecl +[DLWPermissions initialize](id a1, SEL a2)
{
  id v3; // x21
  void *v4; // x20
  UNUserNotificationCenter *v5; // x21
  id v6; // x22
  void *v7; // x21
  _QWORD v8[5]; // [xsp+8h] [xbp-48h] BYREF

  if ( (id)objc_opt_class(&OBJC_CLASS___DLWPermissions) == a1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("group.com.liguangming.PermissionNotificationEnabled")));
    objc_release(v3);
    if ( !v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(
             +[UNUserNotificationCenter currentNotificationCenter](
               &OBJC_CLASS___UNUserNotificationCenter,
               "currentNotificationCenter"));
      v8[0] = _NSConcreteStackBlock;
      v8[1] = 3221225472LL;
      v8[2] = sub_10012BC00;
      v8[3] = &unk_10071BDC0;
      v8[4] = a1;
      -[UNUserNotificationCenter getNotificationSettingsWithCompletionHandler:](
        v5,
        "getNotificationSettingsWithCompletionHandler:",
        v8);
      objc_release(v5);
    }
    v6 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKey:", CFSTR("group.com.liguangming.PermissionLocationEnabled")));
    objc_release(v4);
    objc_release(v6);
    if ( !v7 )
      objc_msgSend(a1, "setBool:forType:", objc_msgSend(a1, "isAllowed:", 1), 1);
    objc_release(v7);
  }
}
