// +[DLWPermissions isAllowed:] @ 0x10012bcf0
bool __cdecl +[DLWPermissions isAllowed:](id a1, SEL a2, signed __int64 a3)
{
  bool v3; // w20
  __int64 v4; // x1
  void *v5; // x20
  unsigned int v6; // w19
  AVAuthorizationStatus v7; // x0
  void *v8; // x0
  void *v9; // x19

  if ( a3 > 1 )
  {
    if ( a3 == 2 )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "fetchRemoteNotificationsAuthorizationStatus"));
      v9 = v8;
      if ( v8 )
        v3 = objc_msgSend(v8, "integerValue") == (void *)2;
      else
        v3 = 0;
      objc_release(v9);
      return v3;
    }
    if ( a3 != 3 )
      return v3;
    v7 = +[PHPhotoLibrary authorizationStatus](&OBJC_CLASS___PHPhotoLibrary, "authorizationStatus");
    return v7 == AVAuthorizationStatusAuthorized;
  }
  if ( !a3 )
  {
    v7 = +[AVCaptureDevice authorizationStatusForMediaType:](
           &OBJC_CLASS___AVCaptureDevice,
           "authorizationStatusForMediaType:",
           AVMediaTypeVideo);
    return v7 == AVAuthorizationStatusAuthorized;
  }
  if ( a3 == 1 )
  {
    if ( (unsigned int)sub_10051E77C(2, 14, 0, 0) )
    {
      v5 = (void *)objc_opt_new(&OBJC_CLASS___CLLocationManager, v4);
      v6 = (unsigned int)objc_msgSend(v5, "authorizationStatus");
      objc_release(v5);
    }
    else
    {
      v6 = +[CLLocationManager authorizationStatus](&OBJC_CLASS___CLLocationManager, "authorizationStatus");
    }
    return v6 - 3 < 2;
  }
  return v3;
}
