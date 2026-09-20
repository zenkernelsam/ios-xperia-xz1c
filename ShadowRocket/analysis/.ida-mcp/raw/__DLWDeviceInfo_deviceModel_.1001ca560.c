// +[DLWDeviceInfo deviceModel] @ 0x1001ca560
id __cdecl +[DLWDeviceInfo deviceModel](id a1, SEL a2)
{
  UIDevice *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[UIDevice currentDevice](&OBJC_CLASS___UIDevice, "currentDevice"));
  v3 = objc_retainAutoreleasedReturnValue(-[UIDevice localizedModel](v2, "localizedModel"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
