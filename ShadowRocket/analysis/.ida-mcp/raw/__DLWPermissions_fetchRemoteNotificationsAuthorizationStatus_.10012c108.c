// +[DLWPermissions fetchRemoteNotificationsAuthorizationStatus] @ 0x10012c108
id __cdecl +[DLWPermissions fetchRemoteNotificationsAuthorizationStatus](id a1, SEL a2)
{
  dispatch_semaphore_t v2; // x19
  UNUserNotificationCenter *v3; // x20
  NSObject *v4; // x19
  dispatch_time_t v5; // x0
  NSNumber *v6; // x20
  void **v8; // [xsp+0h] [xbp-80h] BYREF
  __int64 v9; // [xsp+8h] [xbp-78h]
  __int64 (__fastcall *v10)(); // [xsp+10h] [xbp-70h]
  void *v11; // [xsp+18h] [xbp-68h]
  id v12; // [xsp+20h] [xbp-60h]
  __int64 *v13; // [xsp+28h] [xbp-58h]
  __int64 v14; // [xsp+30h] [xbp-50h] BYREF
  __int64 *v15; // [xsp+38h] [xbp-48h]
  __int64 v16; // [xsp+40h] [xbp-40h]
  __int64 (__fastcall *v17)(); // [xsp+48h] [xbp-38h]
  __int64 (__fastcall *v18)(); // [xsp+50h] [xbp-30h]
  id v19; // [xsp+58h] [xbp-28h]

  v14 = 0;
  v15 = &v14;
  v16 = 0x3032000000LL;
  v17 = sub_10012C26C;
  v18 = sub_10012C27C;
  v19 = 0;
  v2 = dispatch_semaphore_create(0);
  v3 = objc_retainAutoreleasedReturnValue(
         +[UNUserNotificationCenter currentNotificationCenter](
           &OBJC_CLASS___UNUserNotificationCenter,
           "currentNotificationCenter"));
  v8 = _NSConcreteStackBlock;
  v9 = 3254779904LL;
  v10 = sub_10012C284;
  v11 = &unk_10071BE80;
  v13 = &v14;
  v4 = objc_retain(v2);
  v12 = v4;
  -[UNUserNotificationCenter getNotificationSettingsWithCompletionHandler:](
    v3,
    "getNotificationSettingsWithCompletionHandler:",
    &v8);
  objc_release(v3);
  v5 = dispatch_time(0, 5000000000LL);
  v6 = 0;
  if ( !dispatch_semaphore_wait(v4, v5) )
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSNumber numberWithInteger:](
             &OBJC_CLASS___NSNumber,
             "numberWithInteger:",
             objc_msgSend((id)v15[5], "authorizationStatus", v8, v9, v10, v11)));
  objc_release(v12);
  objc_release(v4);
  _Block_object_dispose(&v14, 8);
  objc_release(v19);
  return objc_autoreleaseReturnValue(v6);
}
