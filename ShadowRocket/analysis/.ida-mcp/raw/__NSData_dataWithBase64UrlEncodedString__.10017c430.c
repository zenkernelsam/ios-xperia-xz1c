// +[NSData dataWithBase64UrlEncodedString:] @ 0x10017c430
NSData *__cdecl +[NSData dataWithBase64UrlEncodedString:](id a1, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(
         +[MF_Base64Codec base64StringFromBase64UrlEncodedString:](
           &OBJC_CLASS___MF_Base64Codec,
           "base64StringFromBase64UrlEncodedString:",
           a3));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "dataWithBase64String:", v4));
  objc_release(v4);
  return (NSData *)objc_autoreleaseReturnValue(v5);
}
