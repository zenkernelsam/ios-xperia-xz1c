// -[NSString base64UrlEncodedString] @ 0x10017c320
id __cdecl -[NSString base64UrlEncodedString](NSString *self, SEL a2)
{
  id v2; // x20
  id v3; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[NSString base64String](self, "base64String"));
  v3 = objc_retainAutoreleasedReturnValue(
         +[MF_Base64Codec base64UrlEncodedStringFromBase64String:](
           &OBJC_CLASS___MF_Base64Codec,
           "base64UrlEncodedStringFromBase64String:",
           v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
