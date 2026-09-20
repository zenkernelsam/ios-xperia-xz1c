// -[DLWPacketTunnelProvider showTitle:message:completionHandler:] @ 0x1001868b8 size=0x248
void __cdecl -[DLWPacketTunnelProvider showTitle:message:completionHandler:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  __CFString *v7; // x19
  id v8; // x20
  id v9; // x21
  id v10; // x23
  void *v11; // x22
  __int64 v12; // x1
  void *v13; // x23
  const __CFString *v14; // x2
  UNNotificationSound *v15; // x24
  UNTimeIntervalNotificationTrigger *v16; // x24
  NSUUID *v17; // x26
  NSString *v18; // x27
  UNNotificationRequest *v19; // x25
  UNUserNotificationCenter *v20; // x26
  _QWORD v21[4]; // [xsp+8h] [xbp-78h] BYREF
  id v22; // [xsp+28h] [xbp-58h]

  v7 = (__CFString *)objc_retain(a3);
  v8 = objc_retain(a4);
  v9 = objc_retain(a5);
  v10 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKey:", CFSTR("group.com.liguangming.PermissionNotificationEnabled")));
  objc_release(v10);
  if ( !v11 || (unsigned int)objc_msgSend(v11, "boolValue") )
  {
    v13 = (void *)objc_opt_new(&OBJC_CLASS___UNMutableNotificationContent, v12);
    objc_msgSend(v13, "setCategoryIdentifier:", CFSTR("VPN"));
    if ( v7 )
      v14 = v7;
    else
      v14 = CFSTR("VPN");
    objc_msgSend(v13, "setTitle:", v14);
    v15 = objc_retainAutoreleasedReturnValue(+[UNNotificationSound defaultSound](&OBJC_CLASS___UNNotificationSound, "defaultSound"));
    objc_msgSend(v13, "setSound:", v15);
    objc_release(v15);
    objc_msgSend(v13, "setBody:", v8);
    v16 = objc_retainAutoreleasedReturnValue(
            +[UNTimeIntervalNotificationTrigger triggerWithTimeInterval:repeats:](
              &OBJC_CLASS___UNTimeIntervalNotificationTrigger,
              "triggerWithTimeInterval:repeats:",
              0,
              1.0));
    v17 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
    v18 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v17, "UUIDString"));
    v19 = objc_retainAutoreleasedReturnValue(
            +[UNNotificationRequest requestWithIdentifier:content:trigger:](
              &OBJC_CLASS___UNNotificationRequest,
              "requestWithIdentifier:content:trigger:",
              v18,
              v13,
              v16));
    objc_release(v18);
    objc_release(v17);
    v20 = objc_retainAutoreleasedReturnValue(
            +[UNUserNotificationCenter currentNotificationCenter](
              &OBJC_CLASS___UNUserNotificationCenter,
              "currentNotificationCenter"));
    v21[0] = _NSConcreteStackBlock;
    v21[1] = 3254779904LL;
    v21[2] = sub_100186B00;
    v21[3] = &unk_10071D308;
    v22 = objc_retain(v9);
    -[UNUserNotificationCenter addNotificationRequest:withCompletionHandler:](
      v20,
      "addNotificationRequest:withCompletionHandler:",
      v19,
      v21);
    objc_release(v20);
    objc_release(v22);
    objc_release(v19);
    objc_release(v16);
    objc_release(v13);
  }
  objc_release(v11);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
}