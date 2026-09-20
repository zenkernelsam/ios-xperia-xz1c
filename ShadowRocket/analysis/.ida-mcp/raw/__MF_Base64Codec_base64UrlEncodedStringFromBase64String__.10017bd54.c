// +[MF_Base64Codec base64UrlEncodedStringFromBase64String:] @ 0x10017bd54
id __cdecl +[MF_Base64Codec base64UrlEncodedStringFromBase64String:](id a1, SEL a2, id a3)
{
  void *v3; // x19
  void *v4; // x20
  void *v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "stringByReplacingOccurrencesOfString:withString:", CFSTR("="), &stru_100735290));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByReplacingOccurrencesOfString:withString:", CFSTR("+"), CFSTR("-")));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByReplacingOccurrencesOfString:withString:", CFSTR("/"), CFSTR("_")));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
