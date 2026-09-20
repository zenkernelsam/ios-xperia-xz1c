// +[MF_Base64Codec base64StringFromBase64UrlEncodedString:] @ 0x10017bc9c
id __cdecl +[MF_Base64Codec base64StringFromBase64UrlEncodedString:](id a1, SEL a2, id a3)
{
  void *v3; // x20
  void *v4; // x19
  unsigned __int64 v5; // x8
  const __CFString *v6; // x2
  void *v7; // x20

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "stringByReplacingOccurrencesOfString:withString:", CFSTR("-"), CFSTR("+")));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByReplacingOccurrencesOfString:withString:", CFSTR("_"), CFSTR("/")));
  objc_release(v3);
  v5 = (unsigned __int64)objc_msgSend(v4, "length") & 3;
  if ( v5 == 2 )
  {
    v6 = CFSTR("==");
    goto LABEL_5;
  }
  if ( v5 == 3 )
  {
    v6 = CFSTR("=");
LABEL_5:
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAppendingString:", v6));
    objc_release(v4);
    v4 = v7;
  }
  return objc_autoreleaseReturnValue(v4);
}
