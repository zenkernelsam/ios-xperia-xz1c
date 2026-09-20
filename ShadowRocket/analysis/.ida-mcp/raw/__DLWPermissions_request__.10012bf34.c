// +[DLWPermissions request:] @ 0x10012bf34
void __cdecl +[DLWPermissions request:](id a1, SEL a2, signed __int64 a3)
{
  id v3; // x19
  void *v4; // x20
  UNUserNotificationCenter *v6; // x20
  _QWORD v7[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( a3 > 1 )
  {
    if ( a3 == 2 )
    {
      v6 = objc_retainAutoreleasedReturnValue(
             +[UNUserNotificationCenter currentNotificationCenter](
               &OBJC_CLASS___UNUserNotificationCenter,
               "currentNotificationCenter"));
      v7[0] = _NSConcreteStackBlock;
      v7[1] = 3221225472LL;
      v7[2] = sub_10012C088;
      v7[3] = &unk_10071BE20;
      v7[4] = a1;
      -[UNUserNotificationCenter requestAuthorizationWithOptions:completionHandler:](
        v6,
        "requestAuthorizationWithOptions:completionHandler:",
        7,
        v7);
      objc_release(v6);
    }
    else if ( a3 == 3 )
    {
      +[PHPhotoLibrary requestAuthorization:](&OBJC_CLASS___PHPhotoLibrary, "requestAuthorization:", &stru_10071BE60);
    }
  }
  else if ( a3 )
  {
    if ( a3 == 1
      && (unsigned int)+[CLLocationManager authorizationStatus](&OBJC_CLASS___CLLocationManager, "authorizationStatus")
       - 5 <= 0xFFFFFFFD )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWPermissionsStored shared](&OBJC_CLASS___DLWPermissionsStored, "shared"));
      v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "locationManager"));
      objc_msgSend(v4, "requestWhenInUseAuthorization");
      objc_release(v4);
      objc_release(v3);
    }
  }
  else
  {
    +[AVCaptureDevice requestAccessForMediaType:completionHandler:](
      &OBJC_CLASS___AVCaptureDevice,
      "requestAccessForMediaType:completionHandler:",
      AVMediaTypeVideo,
      &stru_10071BE00);
  }
}
