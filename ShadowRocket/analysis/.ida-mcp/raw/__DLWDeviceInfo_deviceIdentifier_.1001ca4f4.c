// +[DLWDeviceInfo deviceIdentifier] @ 0x1001ca4f4
id __cdecl +[DLWDeviceInfo deviceIdentifier](id a1, SEL a2)
{
  UIDevice *v2; // x19
  NSUUID *v3; // x20
  NSString *v4; // x21

  v2 = objc_retainAutoreleasedReturnValue(+[UIDevice currentDevice](&OBJC_CLASS___UIDevice, "currentDevice"));
  v3 = objc_retainAutoreleasedReturnValue(-[UIDevice identifierForVendor](v2, "identifierForVendor"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v3, "UUIDString"));
  objc_release(v3);
  objc_release(v2);
  return objc_autoreleaseReturnValue(v4);
}
