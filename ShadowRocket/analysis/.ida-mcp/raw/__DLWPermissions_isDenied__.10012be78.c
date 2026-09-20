// +[DLWPermissions isDenied:] @ 0x10012be78
bool __cdecl +[DLWPermissions isDenied:](id a1, SEL a2, signed __int64 a3)
{
  bool v3; // w20
  AVAuthorizationStatus v5; // x0
  void *v6; // x0
  void *v7; // x19

  if ( a3 <= 1 )
  {
    if ( a3 )
    {
      if ( a3 != 1 )
        return v3;
      return +[CLLocationManager authorizationStatus](&OBJC_CLASS___CLLocationManager, "authorizationStatus") == kCLAuthorizationStatusDenied;
    }
    v5 = +[AVCaptureDevice authorizationStatusForMediaType:](
           &OBJC_CLASS___AVCaptureDevice,
           "authorizationStatusForMediaType:",
           AVMediaTypeVideo);
    return v5 == AVAuthorizationStatusDenied;
  }
  if ( a3 != 2 )
  {
    if ( a3 != 3 )
      return v3;
    v5 = +[PHPhotoLibrary authorizationStatus](&OBJC_CLASS___PHPhotoLibrary, "authorizationStatus");
    return v5 == AVAuthorizationStatusDenied;
  }
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "fetchRemoteNotificationsAuthorizationStatus"));
  v7 = v6;
  if ( v6 )
    v3 = objc_msgSend(v6, "integerValue") == (void *)1;
  else
    v3 = 0;
  objc_release(v7);
  return v3;
}
