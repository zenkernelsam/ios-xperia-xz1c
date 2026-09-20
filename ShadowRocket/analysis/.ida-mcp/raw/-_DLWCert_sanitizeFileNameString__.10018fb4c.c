// -[DLWCert sanitizeFileNameString:] @ 0x10018fb4c
id __cdecl -[DLWCert sanitizeFileNameString:](DLWCert *self, SEL a2, id a3)
{
  id v3; // x20
  NSCharacterSet *v4; // x19
  void *v5; // x21
  void *v6; // x20

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSCharacterSet characterSetWithCharactersInString:](
           &OBJC_CLASS___NSCharacterSet,
           "characterSetWithCharactersInString:",
           CFSTR("/\\?%*|\"<>")));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "dlw_componentsSeparatedByCharactersInSet:", v4));
  objc_release(v3);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "componentsJoinedByString:", CFSTR("-")));
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
