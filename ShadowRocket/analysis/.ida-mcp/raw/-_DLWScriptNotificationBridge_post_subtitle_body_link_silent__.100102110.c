// -[DLWScriptNotificationBridge post:subtitle:body:link:silent:] @ 0x100102110
void __cdecl -[DLWScriptNotificationBridge post:subtitle:body:link:silent:](
        DLWScriptNotificationBridge *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v11; // x19
  id v12; // x26
  id v13; // x21
  id v14; // x22
  id v15; // x23
  id v16; // x25
  void *v17; // x24
  __int64 v18; // x1
  void *v19; // x25
  UNNotificationSound *v20; // x26
  void *v21; // x27
  void *v22; // x27
  void *v23; // x27
  void *v24; // x27
  void *v25; // x27
  void *v26; // x27
  void *v27; // x0
  void *v28; // x27
  void *v29; // x28
  unsigned __int8 v30; // w20
  UNNotificationSound *v31; // x20
  UNNotificationSound *v32; // x0
  void *v33; // x20
  void *v34; // x20
  void *v35; // x20
  unsigned int v36; // w26
  __CFString *v37; // x27
  const __CFString *v38; // x0
  __CFString *v39; // x20
  const __CFString *v40; // x8
  NSDictionary *v41; // x28
  UNNotificationSound *v42; // x20
  UNTimeIntervalNotificationTrigger *v43; // x20
  NSUUID *v44; // x27
  NSString *v45; // x28
  UNNotificationRequest *v46; // x26
  UNUserNotificationCenter *v47; // x27
  id v48; // [xsp+0h] [xbp-80h]
  void *v49; // [xsp+0h] [xbp-80h]
  _QWORD v50[2]; // [xsp+8h] [xbp-78h] BYREF
  _QWORD v51[2]; // [xsp+18h] [xbp-68h] BYREF

  v11 = objc_retain(a3);
  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v15 = objc_retain(a7);
  v16 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectForKey:", CFSTR("group.com.liguangming.PermissionNotificationEnabled")));
  objc_release(v16);
  if ( !v17 || (unsigned int)objc_msgSend(v17, "boolValue") )
  {
    v19 = (void *)objc_opt_new(&OBJC_CLASS___UNMutableNotificationContent, v18);
    v48 = v12;
    if ( (unsigned int)objc_msgSend(v11, "isObject") )
    {
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "toDictionary"));
      v21 = objc_retainAutoreleasedReturnValue(-[UNNotificationSound objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("title")));
      objc_release(v21);
      if ( v21 )
      {
        v22 = objc_retainAutoreleasedReturnValue(-[UNNotificationSound objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("title")));
        objc_msgSend(v19, "setTitle:", v22);
        objc_release(v22);
      }
      v23 = objc_retainAutoreleasedReturnValue(-[UNNotificationSound objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("subtitle"), v48));
      objc_release(v23);
      if ( v23 )
      {
        v24 = objc_retainAutoreleasedReturnValue(-[UNNotificationSound objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("subtitle")));
        objc_msgSend(v19, "setTitle:", v24);
        objc_release(v24);
      }
      v25 = objc_retainAutoreleasedReturnValue(-[UNNotificationSound objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("body")));
      objc_release(v25);
      if ( v25 )
      {
        v26 = objc_retainAutoreleasedReturnValue(-[UNNotificationSound objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("body")));
        objc_msgSend(v19, "setBody:", v26);
        objc_release(v26);
      }
      v27 = objc_retainAutoreleasedReturnValue(-[UNNotificationSound objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("silent")));
      if ( !v27
        || (v28 = v27,
            v29 = objc_retainAutoreleasedReturnValue(-[UNNotificationSound objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", CFSTR("silent"))),
            v30 = (unsigned __int8)objc_msgSend(v29, "boolValue"),
            objc_release(v29),
            objc_release(v28),
            (v30 & 1) == 0) )
      {
        v31 = objc_retainAutoreleasedReturnValue(+[UNNotificationSound defaultSound](&OBJC_CLASS___UNNotificationSound, "defaultSound"));
        objc_msgSend(v19, "setSound:", v31);
        objc_release(v31);
      }
      objc_msgSend(v19, "setUserInfo:", v20);
      v32 = v20;
    }
    else
    {
      if ( ((unsigned int)objc_msgSend(v11, "isString") & 1) != 0 )
      {
        v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "toString"));
        objc_msgSend(v19, "setTitle:", v33);
        objc_release(v33);
      }
      else
      {
        objc_msgSend(v19, "setTitle:", 0);
      }
      if ( ((unsigned int)objc_msgSend(v12, "isString", v12) & 1) != 0 )
      {
        v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "toString"));
        objc_msgSend(v19, "setSubtitle:", v34);
        objc_release(v34);
      }
      else
      {
        objc_msgSend(v19, "setSubtitle:", 0);
      }
      if ( ((unsigned int)objc_msgSend(v13, "isString") & 1) != 0 )
      {
        v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "toString"));
        objc_msgSend(v19, "setBody:", v35);
        objc_release(v35);
      }
      else
      {
        objc_msgSend(v19, "setBody:", 0);
      }
      v50[0] = CFSTR("link");
      v36 = (unsigned int)objc_msgSend(v14, "isString");
      if ( v36 )
        v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "toString"));
      else
        v37 = &stru_100735290;
      v50[1] = CFSTR("body");
      v51[0] = v37;
      v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "body"));
      v39 = (__CFString *)v38;
      if ( v38 )
        v40 = v38;
      else
        v40 = &stru_100735290;
      v51[1] = v40;
      v41 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObjects:forKeys:count:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObjects:forKeys:count:",
                v51,
                v50,
                2));
      objc_msgSend(v19, "setUserInfo:", v41);
      objc_release(v41);
      objc_release(v39);
      if ( v36 )
        objc_release(v37);
      if ( ((unsigned int)objc_msgSend(v15, "isUndefined") & 1) == 0
        && ((unsigned int)objc_msgSend(v15, "toBool") & 1) != 0 )
      {
        goto LABEL_35;
      }
      v42 = objc_retainAutoreleasedReturnValue(+[UNNotificationSound defaultSound](&OBJC_CLASS___UNNotificationSound, "defaultSound"));
      objc_msgSend(v19, "setSound:", v42);
      v32 = v42;
    }
    objc_release(v32);
LABEL_35:
    objc_msgSend(v19, "setCategoryIdentifier:", CFSTR("Scripting"));
    v43 = objc_retainAutoreleasedReturnValue(
            +[UNTimeIntervalNotificationTrigger triggerWithTimeInterval:repeats:](
              &OBJC_CLASS___UNTimeIntervalNotificationTrigger,
              "triggerWithTimeInterval:repeats:",
              0,
              1.0));
    v44 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v45 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v44, "UUIDString"));
    v46 = objc_retainAutoreleasedReturnValue(
            +[UNNotificationRequest requestWithIdentifier:content:trigger:](
              &OBJC_CLASS___UNNotificationRequest,
              "requestWithIdentifier:content:trigger:",
              v45,
              v19,
              v43));
    objc_release(v45);
    objc_release(v44);
    v47 = objc_retainAutoreleasedReturnValue(
            +[UNUserNotificationCenter currentNotificationCenter](
              &OBJC_CLASS___UNUserNotificationCenter,
              "currentNotificationCenter"));
    -[UNUserNotificationCenter addNotificationRequest:withCompletionHandler:](
      v47,
      "addNotificationRequest:withCompletionHandler:",
      v46,
      &stru_10071B9C0);
    objc_release(v47);
    objc_release(v46);
    objc_release(v43);
    objc_release(v19);
    v12 = v49;
  }
  objc_release(v17);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
}
