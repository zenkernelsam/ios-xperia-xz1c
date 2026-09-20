// -[NSString base64String] @ 0x10017c2cc
id __cdecl -[NSString base64String](NSString *self, SEL a2)
{
  NSData *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](self, "dataUsingEncoding:", 4));
  v3 = objc_retainAutoreleasedReturnValue(+[MF_Base64Codec base64StringFromData:](&OBJC_CLASS___MF_Base64Codec, "base64StringFromData:", v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
