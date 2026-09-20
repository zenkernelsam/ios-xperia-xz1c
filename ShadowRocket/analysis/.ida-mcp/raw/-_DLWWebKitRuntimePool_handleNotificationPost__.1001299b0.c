// -[DLWWebKitRuntimePool handleNotificationPost:] @ 0x1001299b0
void __cdecl -[DLWWebKitRuntimePool handleNotificationPost:](DLWWebKitRuntimePool *self, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  id v5; // x21
  void *v6; // x20
  __int64 v7; // x1
  void *v8; // x21
  void *v9; // x22
  void *v10; // x22
  void *v11; // x22
  void *v12; // x22
  void *v13; // x22
  void *v14; // x22
  void *v15; // x23
  id v16; // x22
  void *v17; // x23
  __int64 v18; // x0
  char isKindOfClass; // w24
  void *v20; // x23
  unsigned __int8 v21; // w24
  UNNotificationSound *v22; // x23
  void *v23; // x0
  void *v24; // x23
  UNTimeIntervalNotificationTrigger *v25; // x24
  NSUUID *v26; // x26
  NSString *v27; // x27
  UNNotificationRequest *v28; // x25
  UNUserNotificationCenter *v29; // x26
  void *v30; // x23
  _QWORD v31[4]; // [xsp+8h] [xbp-78h] BYREF
  id v32; // [xsp+28h] [xbp-58h]

  v3 = objc_retain(a3);
  v4 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKey:", CFSTR("group.com.liguangming.PermissionNotificationEnabled")));
    objc_release(v5);
    if ( v6 && !(unsigned int)objc_msgSend(v6, "boolValue") )
    {
LABEL_17:
      objc_release(v6);
      goto LABEL_18;
    }
    v8 = (void *)objc_opt_new(&OBJC_CLASS___UNMutableNotificationContent, v7);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("title")));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("title")));
      objc_msgSend(v8, "setTitle:", v10);
      objc_release(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("subtitle")));
    objc_release(v11);
    if ( v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("subtitle")));
      objc_msgSend(v8, "setSubtitle:", v12);
      objc_release(v12);
    }
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("body")));
    objc_release(v13);
    if ( v13 )
    {
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("body")));
      objc_msgSend(v8, "setBody:", v14);
      objc_release(v14);
    }
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("options")));
    v16 = objc_retainAutoreleasedReturnValue((id)sub_100129DD8());
    objc_release(v15);
    if ( v16 )
    {
      v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectForKeyedSubscript:", CFSTR("sound")));
      v18 = objc_opt_class(&OBJC_CLASS___NSNumber);
      isKindOfClass = objc_opt_isKindOfClass(v17, v18);
      objc_release(v17);
      if ( (isKindOfClass & 1) != 0 )
      {
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectForKeyedSubscript:", CFSTR("sound")));
        v21 = (unsigned __int8)objc_msgSend(v20, "boolValue");
        objc_release(v20);
        if ( (v21 & 1) == 0 )
        {
LABEL_14:
          v23 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
          v24 = v23;
          if ( v16 )
          {
            v31[0] = _NSConcreteStackBlock;
            v31[1] = 3254779904LL;
            v31[2] = sub_100129E30;
            v31[3] = &unk_100719130;
            v32 = objc_retain(v23);
            objc_msgSend(v16, "enumerateKeysAndObjectsUsingBlock:", v31);
            objc_release(v32);
          }
          objc_msgSend(v8, "setUserInfo:", v24);
          objc_msgSend(v8, "setCategoryIdentifier:", CFSTR("Scripting"));
          v25 = objc_retainAutoreleasedReturnValue(
                  +[UNTimeIntervalNotificationTrigger triggerWithTimeInterval:repeats:](
                    &OBJC_CLASS___UNTimeIntervalNotificationTrigger,
                    "triggerWithTimeInterval:repeats:",
                    0,
                    1.0));
          v26 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
          v27 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v26, "UUIDString"));
          v28 = objc_retainAutoreleasedReturnValue(
                  +[UNNotificationRequest requestWithIdentifier:content:trigger:](
                    &OBJC_CLASS___UNNotificationRequest,
                    "requestWithIdentifier:content:trigger:",
                    v27,
                    v8,
                    v25));
          objc_release(v27);
          objc_release(v26);
          v29 = objc_retainAutoreleasedReturnValue(
                  +[UNUserNotificationCenter currentNotificationCenter](
                    &OBJC_CLASS___UNUserNotificationCenter,
                    "currentNotificationCenter"));
          -[UNUserNotificationCenter addNotificationRequest:withCompletionHandler:](
            v29,
            "addNotificationRequest:withCompletionHandler:",
            v28,
            &stru_10071BD20);
          objc_release(v29);
          objc_release(v28);
          objc_release(v25);
          objc_release(v24);
          objc_release(v16);
          objc_release(v8);
          goto LABEL_17;
        }
      }
      else
      {
        v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectForKeyedSubscript:", CFSTR("silent")));
        objc_release(v30);
        if ( v30 )
          goto LABEL_14;
      }
    }
    v22 = objc_retainAutoreleasedReturnValue(+[UNNotificationSound defaultSound](&OBJC_CLASS___UNNotificationSound, "defaultSound"));
    objc_msgSend(v8, "setSound:", v22);
    objc_release(v22);
    goto LABEL_14;
  }
LABEL_18:
  objc_release(v3);
}
